// Win32 counterparts of the X11 and Wayland hooks in glfw.c.
enum { TRANSFER_LIMIT = 16 * 1024 * 1024 };

int rlb_wayland_output(GLFWwindow *handle) { return -1; }

bool rlb_can_activate(void) { return true; }

int rlb_can_copy(size_t length) { return length > TRANSFER_LIMIT ? WIN_LARGE : 0; }

// Text is converted to UTF-8. Images are read only from apps that publish the "PNG" format.
int rlb_selection(bool png, Selection *out)
{
    *out = (Selection){0};
    UINT format = png ? RegisterClipboardFormatW(L"PNG") : CF_UNICODETEXT;
    if (!format || !IsClipboardFormatAvailable(format)) return WIN_MISSING;
    if (!OpenClipboard(NULL)) return WIN_TRANSFER;

    int status = WIN_TRANSFER;
    HANDLE handle = GetClipboardData(format);
    const void *data = handle ? GlobalLock(handle) : NULL;
    if (data) {
        size_t size = GlobalSize(handle), length = 0;
        if (png) length = size;
        else {
            const WCHAR *text = data;
            size_t units = 0;
            while (units < size/sizeof(WCHAR) && text[units]) units++;
            if (units > TRANSFER_LIMIT) length = TRANSFER_LIMIT + 1;
            else if (units) length = WideCharToMultiByte(CP_UTF8, 0, text, (int)units, NULL, 0, NULL, NULL);
        }
        if (length > TRANSFER_LIMIT) status = WIN_LARGE;
        else if (!length) status = 0;
        else if (!(out->data = malloc(length))) status = WIN_ALLOCATION;
        else {
            if (png) memcpy(out->data, data, length);
            else {
                const WCHAR *text = data;
                int units = 0;
                while ((size_t)units < size/sizeof(WCHAR) && text[units]) units++;
                WideCharToMultiByte(CP_UTF8, 0, text, units, (char *)out->data, (int)length, NULL, NULL);
            }
            out->length = length;
            status = 0;
        }
        GlobalUnlock(handle);
    }
    CloseClipboard();
    return status;
}
