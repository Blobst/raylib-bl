_Static_assert(SUPPORT_AUTOMATION_EVENTS && sizeof(AutomationEvent) == 24 &&
               offsetof(AutomationEvent, params) == 8 && INPUT_KEY_UP == 1 && INPUT_KEY_DOWN == 2 &&
               INPUT_MOUSE_BUTTON_UP == 5 && INPUT_MOUSE_BUTTON_DOWN == 6 && INPUT_MOUSE_POSITION == 7 &&
               INPUT_MOUSE_WHEEL_MOTION == 8 && INPUT_GAMEPAD_CONNECT == 9 && INPUT_GAMEPAD_DISCONNECT == 10 &&
               INPUT_GAMEPAD_BUTTON_UP == 11 && INPUT_GAMEPAD_BUTTON_DOWN == 12 && INPUT_GAMEPAD_AXIS_MOTION == 13 &&
               INPUT_TOUCH_UP == 14 && INPUT_TOUCH_DOWN == 15 && INPUT_TOUCH_POSITION == 16 && INPUT_GESTURE == 17,
               "check NativeInputEvent and input_event");
_Static_assert(MAX_KEYBOARD_KEYS == 512 && MAX_MOUSE_BUTTONS == 8 && MAX_TOUCH_POINTS == 8 &&
               MAX_GAMEPAD_BUTTONS == 32 && MAX_GAMEPAD_AXES == 8 && MAX_AUTOMATION_EVENTS == 16384,
               "check recording limits");

typedef struct {
    typeof(CORE.Input) input;
    GesturesData gestures;
    bool mapped[MAX_GAMEPADS];
} InputState;
_Static_assert(sizeof(InputState) <= 4096, "check NativeInputState storage");

static void save_input(unsigned char *storage)
{
    InputState state = { .input = CORE.Input, .gestures = GESTURES };
#if defined(PLATFORM_DESKTOP_GLFW)
    memcpy(state.mapped, rlb_mapped, sizeof state.mapped);
#endif
    memcpy(storage, &state, sizeof state);
}

void rlb_input_restore(const unsigned char *storage)
{
    InputState state;
    memcpy(&state, storage, sizeof state);
    CORE.Input = state.input;
    GESTURES = state.gestures;
#if defined(PLATFORM_DESKTOP_GLFW)
    memcpy(rlb_mapped, state.mapped, sizeof state.mapped);
#endif
}

static bool recordable_vector(Vector2 v)
{
    return fits_mouse_coordinate(v.x) && fits_mouse_coordinate(v.y);
}

static void previous_input(const typeof(CORE.Input) *prior)
{
    memcpy(CORE.Input.Keyboard.previousKeyState, prior->Keyboard.currentKeyState, MAX_KEYBOARD_KEYS);
    memcpy(CORE.Input.Mouse.previousButtonState, prior->Mouse.currentButtonState, MAX_MOUSE_BUTTONS);
    memcpy(CORE.Input.Touch.previousTouchState, prior->Touch.currentTouchState, MAX_TOUCH_POINTS);
    memcpy(CORE.Input.Touch.previousPosition, prior->Touch.position, sizeof prior->Touch.position);
    memcpy(CORE.Input.Gamepad.previousButtonState, prior->Gamepad.currentButtonState, sizeof prior->Gamepad.currentButtonState);
    CORE.Input.Mouse.previousPosition = prior->Mouse.currentPosition;
}

int rlb_input_record(int frame, const unsigned char *history, unsigned char *sample, AutomationEvent *events, size_t capacity)
{
    // Bound all casts in raylib's recorder, including touch positions and signed fixed-point axes.
    if (capacity != 704 || !recordable_vector(CORE.Input.Mouse.currentPosition) ||
        !recordable_vector(CORE.Input.Mouse.currentWheelMove)) return -1;
    for (int i = 0; i < MAX_TOUCH_POINTS; i++)
        if (!recordable_vector(CORE.Input.Touch.position[i])) return -1;
    for (int i = 0; i < MAX_GAMEPADS; i++) for (int j = 0; j < MAX_GAMEPAD_AXES; j++) {
        float value = CORE.Input.Gamepad.axisState[i][j];
        if (!(value >= -1 && value <= 1)) return -1;
    }
    InputState prior;
    memcpy(&prior, history, sizeof prior);
    save_input(sample);
    previous_input(&prior.input);
    // Raylib compares successive scroll deltas, losing identical ticks on adjacent frames.
    CORE.Input.Mouse.previousWheelMove = (Vector2){0};
    AutomationEventList list = { .capacity = (unsigned)capacity, .events = events };
    for (int i = 0; i < MAX_GAMEPADS; i++) {
        bool ready = CORE.Input.Gamepad.ready[i];
        if (ready != prior.input.Gamepad.ready[i]) {
            list.events[list.count++] = (AutomationEvent){ frame, ready ? INPUT_GAMEPAD_CONNECT : INPUT_GAMEPAD_DISCONNECT, {i} };
            if (!ready) memset(CORE.Input.Gamepad.previousButtonState[i], 0, MAX_GAMEPAD_BUTTONS);
        }
    }
    // EndDrawing retains the list and silently truncates it. Bind only for this synchronous sample.
    unsigned counter = CORE.Time.frameCounter;
    int level = logTypeLevel;
    SetTraceLogLevel(LOG_NONE);
    SetAutomationEventBaseFrame(frame);
    SetAutomationEventList(&list);
    StartAutomationEventRecording();
    RecordAutomationEvent();
    StopAutomationEventRecording();
    SetAutomationEventList(NULL);
    CORE.Time.frameCounter = counter;
    SetTraceLogLevel(level);
    rlb_input_restore(sample);
    return list.count == capacity ? -1 : (int)list.count;
}

void rlb_input_replay(unsigned char *history, unsigned char *saved, const AutomationEvent *events, size_t length)
{
    save_input(saved);
    Vector2 scale = CORE.Input.Mouse.scale, offset = CORE.Input.Mouse.offset;
    unsigned flags = GESTURES.enabledFlags;
    rlb_input_restore(history);
    previous_input(&CORE.Input);
    CORE.Input.Keyboard.keyPressedQueueCount = 0;
    CORE.Input.Mouse.scale = scale;
    CORE.Input.Mouse.offset = offset;
    CORE.Input.Mouse.currentWheelMove = (Vector2){0};
    GESTURES = (GesturesData){ .Touch.firstId = -1, .enabledFlags = flags };
    CORE.Input.Gamepad.lastButtonPressed = GAMEPAD_BUTTON_UNKNOWN;
    for (int i = 0; i < MAX_GAMEPADS; i++) {
        memset(CORE.Input.Gamepad.axisState[i], 0, sizeof CORE.Input.Gamepad.axisState[i]);
        CORE.Input.Gamepad.axisState[i][GAMEPAD_AXIS_LEFT_TRIGGER] = -1;
        CORE.Input.Gamepad.axisState[i][GAMEPAD_AXIS_RIGHT_TRIGGER] = -1;
    }
    int level = logTypeLevel;
    SetTraceLogLevel(LOG_NONE);
    for (size_t i = 0; i < length; i++) {
        AutomationEvent event = events[i];
        int slot = event.params[0];
        switch (event.type) {
            case INPUT_GAMEPAD_CONNECT:
            case INPUT_GAMEPAD_DISCONNECT:
                memset(CORE.Input.Gamepad.currentButtonState[slot], 0, MAX_GAMEPAD_BUTTONS);
                memset(CORE.Input.Gamepad.previousButtonState[slot], 0, MAX_GAMEPAD_BUTTONS);
                CORE.Input.Gamepad.axisCount[slot] = event.type == INPUT_GAMEPAD_CONNECT ? 6 : 0;
                break;
            case INPUT_GAMEPAD_BUTTON_UP:
            case INPUT_GAMEPAD_BUTTON_DOWN:
            case INPUT_GAMEPAD_AXIS_MOTION:
                // Stock recordings omit connect events even when a mapped device supplied input.
                CORE.Input.Gamepad.ready[slot] = true;
                CORE.Input.Gamepad.axisCount[slot] = 6;
                if (event.type == INPUT_GAMEPAD_BUTTON_DOWN) CORE.Input.Gamepad.lastButtonPressed = event.params[1];
                break;
            case INPUT_MOUSE_BUTTON_DOWN:
            case INPUT_MOUSE_BUTTON_UP:
                CORE.Input.Touch.currentTouchState[slot] = event.type == INPUT_MOUSE_BUTTON_DOWN;
                break;
            case INPUT_MOUSE_POSITION:
                CORE.Input.Touch.position[0] = (Vector2){ event.params[0], event.params[1] };
                break;
            case INPUT_KEY_UP: case INPUT_KEY_DOWN: case INPUT_MOUSE_WHEEL_MOTION:
            case INPUT_TOUCH_UP: case INPUT_TOUCH_DOWN: case INPUT_TOUCH_POSITION: case INPUT_GESTURE:
                break;
            default: continue;
        }
        PlayAutomationEvent(event);
    }
    SetTraceLogLevel(level);
    CORE.Input.Touch.pointCount = 0;
    for (int i = 0; i < MAX_TOUCH_POINTS; i++)
        if (CORE.Input.Touch.currentTouchState[i]) CORE.Input.Touch.pointCount = 1;
#if defined(PLATFORM_DESKTOP_GLFW)
    memcpy(rlb_mapped, CORE.Input.Gamepad.ready, sizeof rlb_mapped);
#endif
    save_input(history);
}
