// GLFW reports Win32 drops as UTF-8 paths. Publish them as the text/uri-list that drops.blood parses.
static void collect_drop(void)
{
    if (!IsWindowReady() || !IsFileDropped()) return;
    enum { LIMIT = 16 * 1024 * 1024 };
    static const char hex[] = "0123456789ABCDEF";
    FilePathList files = LoadDroppedFiles();
    Selection data = {0};
    size_t capacity = 0;
    int status = 0;
    for (unsigned i = 0; i < files.count; i++) {
        const char *path = files.paths[i];
        size_t length = strlen(path);
        // raylib truncates longer paths.
        if (length >= MAX_FILEPATH_LENGTH - 1) { status = WIN_LARGE; break; }
        size_t need = data.length + 3*length + 16;
        if (need > LIMIT) { status = WIN_LARGE; break; }
        if (need > capacity) {
            capacity = need*2;
            unsigned char *next = realloc(data.data, capacity);
            if (!next) { status = WIN_ALLOCATION; break; }
            data.data = next;
        }
        // UNC paths keep their host, which the parser rejects as not local.
        bool unc = (path[0] == '\\' || path[0] == '/') && (path[1] == '\\' || path[1] == '/');
        const char *prefix = unc ? "file:" : "file:///";
        memcpy(data.data + data.length, prefix, strlen(prefix));
        data.length += strlen(prefix);
        for (size_t j = 0; j < length; j++) {
            unsigned char c = path[j] == '\\' ? '/' : (unsigned char)path[j];
            if (c <= ' ' || c >= 127 || c == '%' || c == '#' || c == '?') {
                data.data[data.length++] = '%';
                data.data[data.length++] = hex[c >> 4];
                data.data[data.length++] = hex[c & 15];
            } else data.data[data.length++] = c;
        }
        data.data[data.length++] = '\n';
    }
    UnloadDroppedFiles(files);
    if (status) {
        free(data.data);
        data = (Selection){0};
    }
    rlb_store_drop(data, status);
}
