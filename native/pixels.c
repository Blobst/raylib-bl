#include "raylib.h"
#include <float.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>

_Static_assert(CHAR_BIT == 8 && sizeof(unsigned short) == 2 && sizeof(int) == 4 &&
               sizeof(float) == 4 && FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128,
               "unexpected pixel storage");

int rlb_pixel_data_size(int width, int height, int format)
{
    // GetPixelDataSize truncates partial compressed blocks and logs on oversized requests.
    int side = 1;
    if (format == PIXELFORMAT_COMPRESSED_ASTC_8x8_RGBA) side = 8;
    else if (format >= PIXELFORMAT_COMPRESSED_DXT1_RGB) side = 4;
    int64_t columns = ((int64_t)width + side - 1)/side;
    int64_t rows = ((int64_t)height + side - 1)/side;
    if ((format == PIXELFORMAT_COMPRESSED_PVRT_RGB) || (format == PIXELFORMAT_COMPRESSED_PVRT_RGBA)) {
        if (columns < 2) columns = 2;
        if (rows < 2) rows = 2;
    }
    int block = GetPixelDataSize(side, side, format);
    int64_t count = columns*rows;
    if ((block <= 0) || (count > (INT_MAX - 1)/block)) return 0;
    return (int)(count*block);
}

enum { PIXEL_OK, PIXEL_UNSUPPORTED, PIXEL_SHORT, PIXEL_INVALID };

int rlb_read_pixel(int format, const unsigned char *data, size_t length, Color *out)
{
    if ((format < PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) || (format > PIXELFORMAT_UNCOMPRESSED_R16G16B16A16))
        return PIXEL_UNSUPPORTED;
    size_t size = (size_t)GetPixelDataSize(1, 1, format);
    if (length < size) return PIXEL_SHORT;

    // GetPixelColor casts the input to float* or unsigned short*, even on unaligned byte slices.
    if (format >= PIXELFORMAT_UNCOMPRESSED_R16) {
        unsigned short halves[4];
        memcpy(halves, data, size);
        for (size_t i = 0; i < size/sizeof(*halves); i++) {
            if ((halves[i] > 0x3c00) && (halves[i] != 0x8000)) return PIXEL_INVALID;
        }
        *out = GetPixelColor(halves, format);
    } else if (format >= PIXELFORMAT_UNCOMPRESSED_R32) {
        float channels[4];
        memcpy(channels, data, size);
        for (size_t i = 0; i < size/sizeof(*channels); i++) {
            if (!(channels[i] >= 0.0f && channels[i] <= 1.0f)) return PIXEL_INVALID;
        }
        *out = GetPixelColor(channels, format);
    } else if ((size == 2) && (format != PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA)) {
        unsigned short packed;
        memcpy(&packed, data, sizeof(packed));
        *out = GetPixelColor(&packed, format);
    } else *out = GetPixelColor(data, format);
    return PIXEL_OK;
}

int rlb_write_pixel(int format, unsigned char *data, size_t length, const Color *color)
{
    if ((format < PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) || (format > PIXELFORMAT_UNCOMPRESSED_R8G8B8A8))
        return PIXEL_UNSUPPORTED;
    size_t size = (size_t)GetPixelDataSize(1, 1, format);
    if (length < size) return PIXEL_SHORT;
    if ((size == 2) && (format != PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA)) {
        unsigned short packed;
        SetPixelColor(&packed, *color, format);
        memcpy(data, &packed, sizeof(packed));
    } else SetPixelColor(data, *color, format);
    return PIXEL_OK;
}
