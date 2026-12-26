#include "images.h"
#include "compat/6.2/alpha.h"
#include "rlgl.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define MAKE_IMAGE(expression) do { \
    int status = image_size(w, h); \
    if (status) return status; \
    IMAGE_TRY(NULL); \
    return rlb_image_commit(out, expression); \
} while (0)

int rlb_image_solid(Image *out, int w, int h, const Color *color)
{
    MAKE_IMAGE(GenImageColor(w, h, *color));
}

int rlb_image_gradient(Image *out, int w, int h, int angle, const Color *a, const Color *b)
{
    if (w == 1 || h == 1) return IMG_SIZE;
    MAKE_IMAGE(GenImageGradientLinear(w, h, angle%360, *a, *b));
}

int rlb_image_radial(Image *out, int w, int h, float density, const Color *a, const Color *b, bool square)
{
    if (!(density >= 0 && density < 1)) return IMG_ARGUMENT;
    MAKE_IMAGE(square ? GenImageGradientSquare(w, h, density, *a, *b) : GenImageGradientRadial(w, h, density, *a, *b));
}

int rlb_image_checked(Image *out, int w, int h, int x, int y, const Color *a, const Color *b)
{
    if (x < 1 || y < 1) return IMG_ARGUMENT;
    MAKE_IMAGE(GenImageChecked(w, h, x, y, *a, *b));
}

int rlb_image_white_noise(Image *out, int w, int h, float factor)
{
    if (!(factor >= 0 && factor <= 1)) return IMG_ARGUMENT;
    MAKE_IMAGE(GenImageWhiteNoise(w, h, factor));
}

int rlb_image_cellular(Image *out, int w, int h, int tile)
{
    if (tile < 1 || tile > w || tile > h) return IMG_ARGUMENT;
    MAKE_IMAGE(GenImageCellular(w, h, tile));
}

int rlb_image_perlin(Image *out, int w, int h, int x, int y, float scale)
{
    // Six noise octaves floor scaled coordinates to signed integers.
    double extent = fmax(fabs((double)x), fabs((double)y)) + IMG_SIDE;
    if (!(scale > 0 && extent*scale < 66000000.0) || extent > INT32_MAX) return IMG_ARGUMENT;
    MAKE_IMAGE(GenImagePerlinNoise(w, h, x, y, scale));
}

int rlb_image_text_bytes(Image *out, int w, int h, const char *text)
{
    MAKE_IMAGE(GenImageText(w, h, text));
}

int rlb_image_from_colors(Image *out, int w, int h, const Color *pixels, size_t length)
{
    int status = image_size(w, h);
    if (status) return status;
    if (length < (size_t)w*h) return IMG_SHORT;
    Image src = { (void *)pixels, w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    IMAGE_TRY(NULL);
    return rlb_image_commit(out, ImageCopy(src));
}

int rlb_image_copy(const Image *src, Image *out, int frame)
{
    Image view = *src;
    if (frame > 0) view.data = (char *)view.data + (size_t)frame*GetPixelDataSize(view.width, view.height, view.format);
    IMAGE_TRY(NULL);
    return rlb_image_commit(out, ImageCopy(view));
}

int rlb_image_region(const Image *src, Image *out, int x, int y, int w, int h)
{
    if (!image_contains(src, x, y, w, h)) return IMG_BOUNDS;
    IMAGE_TRY(NULL);
    return rlb_image_commit(out, ImageFromImage(*src, (Rectangle){ x, y, w, h }));
}

int rlb_image_channel(const Image *src, Image *out, int index)
{
    static const int channels[] = { 0, 1, 2, 3, 3, 4, 4, 4 };
    if (index < 0 || index >= channels[src->format]) return IMG_BOUNDS;
    IMAGE_TRY(NULL);
    return rlb_image_commit(out, ImageFromChannel(*src, index));
}

int rlb_image_level(const Image *src, Image *out, int level)
{
    if (level < 0 || level >= src->mipmaps) return IMG_BOUNDS;
    Image view = *src;
    view.mipmaps = 1;
    for (int i = 0; i < level; ++i) {
        view.data = (char *)view.data + GetPixelDataSize(view.width, view.height, view.format);
        if (view.width > 1) view.width /= 2;
        if (view.height > 1) view.height /= 2;
    }
    IMAGE_TRY(NULL);
    return rlb_image_commit(out, ImageCopy(view));
}

int rlb_image_read(const Image *src, Color *out, size_t length)
{
    size_t count = (size_t)src->width*src->height;
    if (length < count) return IMG_SHORT;
    if (src->format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
        memcpy(out, src->data, count*sizeof(Color));
        return IMG_OK;
    }
    IMAGE_TRY(NULL);
    Color *pixels = LoadImageColors(*src);
    memcpy(out, pixels, count*sizeof(Color));
    UnloadImageColors(pixels);
    return rlb_image_end(IMG_OK, NULL);
}

int rlb_image_bytes(const Image *src, unsigned char *out, size_t length)
{
    size_t bytes = GetPixelDataSize(src->width, src->height, src->format);
    if (length < bytes) return IMG_SHORT;
    memcpy(out, src->data, bytes);
    return IMG_OK;
}

int rlb_image_palette(const Image *src, Color *out, size_t length, int *count)
{
    if (!length) return IMG_SHORT;
    size_t pixels = (size_t)src->width*src->height;
    IMAGE_TRY(NULL);
    Color *palette = LoadImagePalette(*src, (int)(length < pixels ? length : pixels), count);
    memcpy(out, palette, *count*sizeof(Color));
    UnloadImagePalette(palette);
    return rlb_image_end(IMG_OK, NULL);
}

Color rlb_image_color(const Image *src, int x, int y)
{
    return GetImageColor(*src, x, y);
}

int rlb_image_border(const Image *src, float threshold, Rectangle *out)
{
    if (!(threshold >= 0 && threshold <= 1)) return IMG_ARGUMENT;
    IMAGE_TRY(NULL);
    *out = GetImageAlphaBorder(*src, threshold);
    return rlb_image_end(IMG_OK, NULL);
}

// Only mipmap generation maintains the whole chain. Edits must not expose stale levels.
#define EDIT_IMAGE(expression) do { \
    IMAGE_TRY(image->data); \
    Image work = *image; \
    work.mipmaps = 1; \
    expression; \
    return rlb_image_commit(image, work); \
} while (0)

int rlb_image_format(Image *image, int format)
{
    if (format < 1 || format > PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) return IMG_FORMAT;
    EDIT_IMAGE(ImageFormat(&work, format));
}

int rlb_image_crop(Image *image, int x, int y, int w, int h)
{
    if (!image_contains(image, x, y, w, h)) return IMG_BOUNDS;
    EDIT_IMAGE(ImageCrop(&work, (Rectangle){ x, y, w, h }));
}

int rlb_image_alpha_crop(Image *image, float threshold)
{
    if (!(threshold >= 0 && threshold <= 1)) return IMG_ARGUMENT;
    EDIT_IMAGE(ImageAlphaCrop(&work, threshold));
}

int rlb_image_alpha_clear(Image *image, const Color *color, float threshold)
{
    if (!(threshold >= 0 && threshold <= 1)) return IMG_ARGUMENT;
    if (image->format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE || image->format == PIXELFORMAT_UNCOMPRESSED_R5G6B5 ||
        image->format == PIXELFORMAT_UNCOMPRESSED_R8G8B8) return IMG_FORMAT;
    EDIT_IMAGE(rlb_compat_alpha_clear(&work, *color, threshold));
}

int rlb_image_mask(Image *image, const Image *mask)
{
    if (image->width != mask->width || image->height != mask->height) return IMG_SIZE;
    Image base = *mask;
    base.mipmaps = 1;
    EDIT_IMAGE(ImageAlphaMask(&work, base));
}

int rlb_image_premultiply(Image *image)
{
    EDIT_IMAGE(ImageAlphaPremultiply(&work));
}

int rlb_image_blur(Image *image, int radius)
{
    if (radius < 1 || radius > image->width || radius > image->height) return IMG_ARGUMENT;
    EDIT_IMAGE(ImageBlurGaussian(&work, radius));
}

int rlb_image_convolve(Image *image, const float *kernel, size_t length)
{
    if (!length || length > 65536) return IMG_ARGUMENT;
    size_t side = (size_t)sqrt((double)length);
    if (side*side != length) return IMG_ARGUMENT;
    double sum = 0;
    for (size_t i = 0; i < length; ++i) sum += fabs((double)kernel[i]);
    if (!(sum <= 1.0e38)) return IMG_ARGUMENT;
    EDIT_IMAGE(ImageKernelConvolution(&work, kernel, (int)length));
}

int rlb_image_resize(Image *image, int w, int h, bool nearest)
{
    int status = image_size(w, h);
    if (status) return status;
    if (nearest) EDIT_IMAGE(ImageResizeNN(&work, w, h));
    EDIT_IMAGE(ImageResize(&work, w, h));
}

int rlb_image_canvas(Image *image, int w, int h, int x, int y, const Color *fill)
{
    int status = image_size(w, h);
    if (status) return status;
    if (x <= -image->width || y <= -image->height || x >= w || y >= h) return IMG_BOUNDS;
    if (w == image->width && h == image->height) return x || y ? IMG_ARGUMENT : IMG_OK;
    EDIT_IMAGE(ImageResizeCanvas(&work, w, h, x, y, *fill));
}

int rlb_image_pot(Image *image, const Color *fill)
{
    int w = 1, h = 1;
    while (w < image->width) w *= 2;
    while (h < image->height) h *= 2;
    if (w == image->width && h == image->height) return IMG_OK;
    int status = image_size(w, h);
    if (status) return status;
    EDIT_IMAGE(ImageToPOT(&work, *fill));
}

int rlb_image_mipmaps(Image *image)
{
    if (image->mipmaps > 1) return IMG_OK;
    EDIT_IMAGE(ImageMipmaps(&work));
}

int rlb_image_dither(Image *image, int format)
{
    switch (format) {
        case PIXELFORMAT_UNCOMPRESSED_R5G6B5: EDIT_IMAGE(ImageDither(&work, 5, 6, 5, 0));
        case PIXELFORMAT_UNCOMPRESSED_R5G5B5A1: EDIT_IMAGE(ImageDither(&work, 5, 5, 5, 1));
        case PIXELFORMAT_UNCOMPRESSED_R4G4B4A4: EDIT_IMAGE(ImageDither(&work, 4, 4, 4, 4));
        default: return IMG_FORMAT;
    }
}

int rlb_image_flip_vertical(Image *image) { EDIT_IMAGE(ImageFlipVertical(&work)); }
int rlb_image_flip_horizontal(Image *image) { EDIT_IMAGE(ImageFlipHorizontal(&work)); }
int rlb_image_rotate_cw(Image *image) { EDIT_IMAGE(ImageRotateCW(&work)); }
int rlb_image_rotate_ccw(Image *image) { EDIT_IMAGE(ImageRotateCCW(&work)); }

int rlb_image_rotate(Image *image, int degrees)
{
    // ImageRotate interpolates bytes, not packed channel fields.
    float angle = (degrees%360)*PI/180.0f;
    float c = fabsf(cosf(angle)), s = fabsf(sinf(angle));
    int status = image_size((int)(image->width*c + image->height*s), (int)(image->height*c + image->width*s));
    if (status) return status;
    IMAGE_TRY(image->data);
    Image work = *image;
    work.mipmaps = 1;
    if (image_packed(work.format)) ImageFormat(&work, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    ImageRotate(&work, degrees%360);
    return rlb_image_commit(image, work);
}

int rlb_image_tint(Image *image, const Color *tint) { EDIT_IMAGE(ImageColorTint(&work, *tint)); }
int rlb_image_invert(Image *image) { EDIT_IMAGE(ImageColorInvert(&work)); }
int rlb_image_grayscale(Image *image) { EDIT_IMAGE(ImageColorGrayscale(&work)); }

int rlb_image_contrast(Image *image, int contrast)
{
    if (contrast < -100 || contrast > 100) return IMG_ARGUMENT;
    EDIT_IMAGE(ImageColorContrast(&work, contrast));
}

int rlb_image_brightness(Image *image, int brightness)
{
    if (brightness < -255 || brightness > 255) return IMG_ARGUMENT;
    EDIT_IMAGE(ImageColorBrightness(&work, brightness));
}

int rlb_image_replace(Image *image, const Color *before, const Color *after)
{
    EDIT_IMAGE(ImageColorReplace(&work, *before, *after));
}

static int capture_copy(Image *out, const Image *pixels)
{
    IMAGE_TRY(NULL);
    Image value = ImageCopy(*pixels);
#if defined(PLATFORM_MEMORY)
    // swReadPixels already outputs top-down data; rlReadScreenPixels assumes bottom-up GL rows.
    ImageFlipVertical(&value);
#endif
    return rlb_image_commit(out, value);
}

int rlb_image_capture(Image *out)
{
    int status = image_size(GetRenderWidth(), GetRenderHeight());
    if (status) return status;
    rlDrawRenderBatchActive();
    Image pixels = LoadImageFromScreen();
    if (!pixels.data) return IMG_MEMORY;
    status = capture_copy(out, &pixels);
    UnloadImage(pixels);
    return status;
}
