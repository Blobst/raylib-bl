// RL-08: glfwTerminate owns these cursors. Drop the cached pointers on close.
static GLFWcursor *rlb_cursors[MOUSE_CURSOR_NOT_ALLOWED + 1];

static void rlb_compat_cursor(int shape)
{
    if (shape < MOUSE_CURSOR_DEFAULT || shape > MOUSE_CURSOR_NOT_ALLOWED) return;
    if (shape != MOUSE_CURSOR_DEFAULT && !rlb_cursors[shape]) {
        rlb_cursors[shape] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR + shape - MOUSE_CURSOR_ARROW);
        if (!rlb_cursors[shape]) return;
    }
    glfwSetCursor(platform.handle, rlb_cursors[shape]);
    CORE.Input.Mouse.cursor = shape;
}

// RL-10: EnableCursor and DisableCursor warp even when the platform cannot.
static void rlb_compat_cursor_lock(bool lock)
{
    if (!lock) glfwSetInputMode(platform.handle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    if (glfwGetPlatform() != GLFW_PLATFORM_WAYLAND && glfwGetWindowAttrib(platform.handle, GLFW_FOCUSED)) {
        SetMousePosition(CORE.Window.screen.width/2, CORE.Window.screen.height/2);
    } else if (!lock) {
        double x, y;
        glfwGetCursorPos(platform.handle, &x, &y);
        CORE.Input.Mouse.currentPosition = (Vector2){ (float)x, (float)y };
    }
    if (lock) {
        glfwSetInputMode(platform.handle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        if (glfwGetInputMode(platform.handle, GLFW_CURSOR) != GLFW_CURSOR_DISABLED) return;
    }
    if (glfwRawMouseMotionSupported()) glfwSetInputMode(platform.handle, GLFW_RAW_MOUSE_MOTION, lock);
    CORE.Input.Mouse.cursorHidden = lock;
    CORE.Input.Mouse.cursorLocked = lock;
}
