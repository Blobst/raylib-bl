#ifndef RLB_IMAGES_H
#define RLB_IMAGES_H

#include "raylib.h"
#include <stddef.h>
#include <setjmp.h>
#include <stdint.h>

enum {
    IMG_OK, IMG_SIZE, IMG_LIMIT, IMG_MEMORY, IMG_FORMAT, IMG_SHORT, IMG_BOUNDS,
    IMG_ARGUMENT, IMG_DECODE, IMG_ENCODE, IMG_FONT
};

enum { IMG_SIDE = 16384, IMG_PIXELS = 16777216, IMG_BYTES = 268435456 };

static inline int image_size(int width, int height)
{
    if (width < 1 || height < 1) return IMG_SIZE;
    if (width > IMG_SIDE || height > IMG_SIDE || width*height > IMG_PIXELS) return IMG_LIMIT;
    return IMG_OK;
}

static inline bool image_packed(int format)
{
    return format == PIXELFORMAT_UNCOMPRESSED_R5G6B5 || format == PIXELFORMAT_UNCOMPRESSED_R5G5B5A1 ||
           format == PIXELFORMAT_UNCOMPRESSED_R4G4B4A4;
}

static inline bool image_contains(const Image *image, int x, int y, int width, int height)
{
    return x >= 0 && y >= 0 && width > 0 && height > 0 &&
        x <= image->width - width && y <= image->height - height;
}

bool rlb_capture_text(const char *name, const char *text);
bool rlb_export_extension(const char *path, const char *ext);
bool rlb_image_active(void);
void *rlb_image_alloc(size_t count, size_t size, bool zero);
void *rlb_image_realloc(void *ptr, size_t size);
void rlb_image_free(void *ptr);
void *rlb_group_commit(void *pixels);
void rlb_group_release(void *group);

extern _Thread_local jmp_buf rlb_image_fault;
void rlb_image_begin(void *original);
int rlb_image_end(int status, void *keep);
int rlb_image_commit(Image *out, Image value);

// Several 6.2 transforms free the original before allocating the replacement.
// The recovery point must live in the adapter, never in a returned stack frame or across Blood.
#define IMAGE_TRY(original) do { \
    rlb_image_begin(original); \
    if (setjmp(rlb_image_fault)) return rlb_image_end(IMG_MEMORY, NULL); \
} while (0)

#endif
