#include "images.h"
#include "spatial.h"
#include "exports.h"
#include "config.h"
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(Image) == 24 && sizeof(void *) == 8 && offsetof(Image, data) == 0 &&
               offsetof(Image, width) == 8 && offsetof(Image, height) == 12 &&
               offsetof(Image, mipmaps) == 16 && offsetof(Image, format) == 20, "check NativeImage");

typedef union Block Block;
union Block {
    struct { Block *prev, *next; } link;
    max_align_t alignment;
};

typedef struct { void *data; size_t size; } Buffer;

_Thread_local jmp_buf rlb_image_fault;
static _Thread_local struct {
    bool active;
    Block *first;
    void *original;
    const unsigned char *input;
    int length;
    Buffer output;
} scope;

void rlb_image_begin(void *original)
{
    scope.active = true;
    scope.original = original;
}

static void link_block(Block *block)
{
    block->link.prev = NULL;
    block->link.next = scope.first;
    if (scope.first) scope.first->link.prev = block;
    scope.first = block;
}

static void unlink_block(Block *block)
{
    if (block->link.prev) block->link.prev->link.next = block->link.next;
    else scope.first = block->link.next;
    if (block->link.next) block->link.next->link.prev = block->link.prev;
}

// rtextures and its bundled codecs do not consistently check allocation failures.
// Only a guarded CPU call uses tracked blocks. Font, screenshot and renderer calls
// outside a guard must keep their ordinary, cross-module malloc/free ABI.
void *rlb_image_alloc(size_t count, size_t size, bool zero)
{
    if (!scope.active) return zero ? calloc(count, size) : malloc(size);
    if (count && size > IMG_BYTES/count) longjmp(rlb_image_fault, 1);
    size_t bytes = sizeof(Block) + count*size;
    Block *block = zero ? calloc(1, bytes) : malloc(bytes);
    if (!block) longjmp(rlb_image_fault, 1);
    link_block(block);
    return block + 1;
}

void *rlb_image_realloc(void *ptr, size_t size)
{
    if (!scope.active) return realloc(ptr, size);
    if (!ptr) return rlb_image_alloc(1, size, false);
    if (size > IMG_BYTES) longjmp(rlb_image_fault, 1);
    Block *old = (Block *)ptr - 1;
    unlink_block(old);
    Block *block = realloc(old, sizeof(Block) + size);
    if (!block) {
        free(old);
        longjmp(rlb_image_fault, 1);
    }
    link_block(block);
    return block + 1;
}

void rlb_image_free(void *ptr)
{
    if (!scope.active) { free(ptr); return; }
    if (!ptr || ptr == scope.original || ptr == scope.output.data) return;
    Block *block = (Block *)ptr - 1;
    unlink_block(block);
    free(block);
}

bool rlb_image_active(void) { return scope.active; }

void *rlb_group_commit(void *pixels)
{
    if (pixels) unlink_block((Block *)pixels - 1);
    Block *group = scope.first;
    memset(&scope, 0, sizeof(scope));
    return group;
}

void rlb_group_release(void *group)
{
    for (Block *block = group, *next; block; block = next) {
        next = block->link.next;
        free(block);
    }
}

int rlb_image_end(int status, void *keep)
{
    Block *next;
    for (Block *block = scope.first; block; block = next) {
        next = block->link.next;
        if (block + 1 != keep) free(block);
    }
    memset(&scope, 0, sizeof(scope));
    return status;
}

void rlb_image_close(const Image *image)
{
    Image owned = *image;
    owned.data = (Block *)owned.data - 1;
    UnloadImage(owned);
}

int rlb_image_commit(Image *out, Image value)
{
    if (!IsImageValid(value)) return rlb_image_end(IMG_MEMORY, NULL);
    if (scope.original && scope.original != value.data) free((Block *)scope.original - 1);
    *out = value;
    return rlb_image_end(IMG_OK, value.data);
}

// Route file entry points to already checked bytes and a single owned output, not
// raylib's process-wide file callbacks. Blood's Fs performs the actual reads/writes.
static unsigned char *image_load_bytes(const char *name, int *size)
{
    if (!scope.active) return LoadFileData(name, size);
    *size = scope.length;
    return (unsigned char *)scope.input;
}

static void image_unload_bytes(unsigned char *bytes)
{
    if (!scope.active) UnloadFileData(bytes);
}

static bool image_save_bytes(const char *name, const void *data, int size)
{
    if (!scope.active) return SaveFileData(name, data, size);
    if (!data || size < 1) return false;
    scope.output = (Buffer){ (void *)data, (size_t)size };
    return true;
}

bool rlb_capture_text(const char *name, const char *text)
{
    if (!scope.active) return SaveFileText(name, text);
    return image_save_bytes(name, text, (int)strlen(text));
}

bool rlb_export_extension(const char *path, const char *ext)
{
    if (!scope.active) return IsFileExtension(path, ext);
    const char *suffix = GetFileExtension(path);
    return suffix && strcmp(suffix, ext) == 0;
}

#undef RL_MALLOC
#undef RL_CALLOC
#undef RL_REALLOC
#undef RL_FREE
#undef TRACELOG
#define RL_MALLOC(size) rlb_image_alloc(1, size, false)
#define RL_CALLOC(n, size) rlb_image_alloc(n, size, true)
#define RL_REALLOC rlb_image_realloc
#define RL_FREE rlb_image_free
#define TRACELOG(level, ...) do { if (!scope.active) TraceLog(level, __VA_ARGS__); } while (0)
#define LoadFileData image_load_bytes
#define UnloadFileData image_unload_bytes
#define SaveFileData image_save_bytes
#define SaveFileText rlb_capture_text
#define IsFileExtension rlb_export_extension
#define GetFileNameWithoutExt(name) (scope.active ? (name) : GetFileNameWithoutExt(name))
#include "fonts.h"
// RL-31: ImageTextEx must allocate the same bounds we measured on the CPU.
#define MeasureTextEx rlb_compat_text_size
#include "rtextures.c"
#undef MeasureTextEx

static uint32_t big_endian(const unsigned char *data)
{
    return (uint32_t)data[0] << 24 | (uint32_t)data[1] << 16 | (uint32_t)data[2] << 8 | data[3];
}

int rlb_image_decode(Image *out, const unsigned char *data, size_t length, bool animated, bool file, int *frames)
{
    if (length > IMG_BYTES) return IMG_LIMIT;
    if (length < 8) return IMG_DECODE;
    const char *path;
    if (!memcmp(data, "\x89PNG\r\n\032\n", 8)) path = "asset.png";
    else if (!memcmp(data, "BM", 2)) path = "asset.bmp";
    else if (!memcmp(data, "GIF87a", 6) || !memcmp(data, "GIF89a", 6)) path = "asset.gif";
    else if (!memcmp(data, "qoif", 4)) path = "asset.qoi";
    else return IMG_FORMAT;

    IMAGE_TRY(NULL);
    int width, height, channels;
    const char *extension = GetFileExtension(path);
    if (!strcmp(extension, ".qoi")) {
        // raylib indexes byte 12 before checking the QOI header length.
        if (length < 22 || (data[12] != 3 && data[12] != 4) || data[13] > 1 ||
            memcmp(data + length - 8, "\0\0\0\0\0\0\0\1", 8)) return rlb_image_end(IMG_DECODE, NULL);
        if (big_endian(data + 4) > IMG_SIDE || big_endian(data + 8) > IMG_SIDE)
            return rlb_image_end(IMG_LIMIT, NULL);
        width = big_endian(data + 4);
        height = big_endian(data + 8);
    } else if (!stbi_info_from_memory(data, (int)length, &width, &height, &channels)) {
        return rlb_image_end(IMG_DECODE, NULL);
    }
    int status = image_size(width, height);
    if (status) return rlb_image_end(status, NULL);
    *frames = 1;
    Image value;
    if (file) {
        scope.input = data;
        scope.length = (int)length;
        value = animated ? LoadImageAnim(path, frames) : LoadImage(path);
    } else {
        value = animated ? LoadImageAnimFromMemory(extension, data, (int)length, frames)
                         : LoadImageFromMemory(extension, data, (int)length);
    }
    if (!IsImageValid(value) || value.width != width || value.height != height || *frames < 1)
        return rlb_image_end(IMG_DECODE, NULL);
    return rlb_image_commit(out, value);
}

int rlb_image_raw_size(int w, int h, int format, uint64_t *size)
{
    int status = image_size(w, h);
    if (status) return status;
    if (format < 1 || format > PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) return IMG_FORMAT;
    *size = GetPixelDataSize(w, h, format);
    return IMG_OK;
}

int rlb_image_raw_level(Image *out, const unsigned char *data, size_t length, int w, int h, int format)
{
    uint64_t size;
    int status = rlb_image_raw_size(w, h, format, &size);
    if (status) return status;
    if (size > length) return IMG_SHORT;
    IMAGE_TRY(NULL);
    scope.input = data;
    scope.length = (int)size;
    return rlb_image_commit(out, LoadImageRaw("asset.raw", w, h, format, 0));
}

int rlb_image_encode(const Image *source, int kind, const char *name, Buffer *out)
{
    if (kind == 2 && !rlb_export_identifier(name)) return IMG_ARGUMENT;
    IMAGE_TRY(NULL);
    Image image = *source;
    image.mipmaps = 1;
    if (kind == 2) {
        if (!ExportImageAsCode(image, name)) return rlb_image_end(IMG_ENCODE, NULL);
    } else {
        // ExportImageToMemory assumes four bytes per pixel for all packed formats.
        if (image_packed(image.format)) {
            image = ImageCopy(image);
            ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        }
        if (kind == 1) {
            if (!ExportImage(image, "asset.png")) return rlb_image_end(IMG_ENCODE, NULL);
        } else {
            int size = 0;
            void *data = ExportImageToMemory(image, ".png", &size);
            if (!data || size <= 0) return rlb_image_end(IMG_ENCODE, NULL);
            scope.output = (Buffer){ data, (size_t)size };
        }
    }
    *out = scope.output;
    return rlb_image_end(IMG_OK, out->data);
}

void rlb_image_take(const Buffer *buffer, unsigned char *out, size_t length)
{
    if (length == buffer->size) memcpy(out, buffer->data, length);
    free((Block *)buffer->data - 1);
}

static int encode_geometry(const Mesh *mesh, bool code, const char *name, Buffer *out)
{
    IMAGE_TRY(NULL);
    bool success = code ? ExportMeshAsCode(*mesh, name) : ExportMesh(*mesh, "mesh.obj");
    if (!success || !scope.output.data) return rlb_image_end(IMG_ENCODE, NULL);
    *out = scope.output;
    return rlb_image_end(IMG_OK, out->data);
}

int rlb_mesh_encode(const NativeMesh *raw, bool code, const char *name, Buffer *out)
{
    if (code && !rlb_export_identifier(name)) return IMG_ARGUMENT;
    ExportLocale locale;
    if (!rlb_export_begin(&locale)) return IMG_MEMORY;
    int status = encode_geometry(raw->mesh, code, name, out);
    rlb_export_end(locale);
    return status;
}
