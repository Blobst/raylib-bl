#include "images.h"
#include "fonts.h"
#include <math.h>

static bool coordinate(int x) { return x >= -IMG_SIDE && x <= IMG_SIDE; }
static bool point(const Vector2 *p) { return fabsf(p->x) <= IMG_SIDE && fabsf(p->y) <= IMG_SIDE; }
static bool box(const Rectangle *r)
{
    return fabsf(r->x) <= IMG_SIDE && fabsf(r->y) <= IMG_SIDE &&
           r->width >= 1 && r->width <= IMG_SIDE && r->height >= 1 && r->height <= IMG_SIDE;
}

// Bound raylib's signed barycentric edge accumulators even for offscreen vertices.
static bool vertex(const Vector2 *p)
{
    return p->x >= -8192 && p->y >= -8192 && p->x <= IMG_SIDE && p->y <= IMG_SIDE;
}

static bool path(const Vector2 *p, size_t count, bool triangles)
{
    if (count > INT32_MAX || count < (triangles ? 3 : 2)) return false;
    for (size_t i = 0; i < count; ++i) {
        if (triangles ? !vertex(&p[i]) : !point(&p[i])) return false;
    }
    return true;
}

void rlb_image_clear(Image *dst, const Color *color)
{
    dst->mipmaps = 1;
    ImageClearBackground(dst, *color);
}

void rlb_image_draw_pixel_at(Image *dst, int x, int y, const Color *color)
{
    dst->mipmaps = 1;
    ImageDrawPixel(dst, x, y, *color);
}

void rlb_image_draw_pixel(Image *dst, const Vector2 *position, const Color *color)
{
    if (!point(position)) return;
    dst->mipmaps = 1;
    ImageDrawPixelV(dst, *position, *color);
}

void rlb_image_draw_line_at(Image *dst, int x1, int y1, int x2, int y2, const Color *color)
{
    if (!(coordinate(x1) && coordinate(x2) && coordinate(y1) && coordinate(y2))) return;
    dst->mipmaps = 1;
    ImageDrawLine(dst, x1, y1, x2, y2, *color);
}

void rlb_image_draw_line(Image *dst, const Vector2 *start, const Vector2 *end, const Color *color)
{
    if (!(point(start) && point(end))) return;
    dst->mipmaps = 1;
    ImageDrawLineV(dst, *start, *end, *color);
}

void rlb_image_draw_thick_line(Image *dst, const Vector2 *start, const Vector2 *end, int thickness, const Color *color)
{
    if (!(point(start) && point(end) && thickness > 0 && thickness <= IMG_SIDE)) return;
    dst->mipmaps = 1;
    ImageDrawLineEx(dst, *start, *end, thickness, *color);
}

void rlb_image_draw_line_strip(Image *dst, const Vector2 *points, size_t count, const Color *color)
{
    if (!path(points, count, false)) return;
    dst->mipmaps = 1;
    ImageDrawLineStrip(dst, points, (int)count, *color);
}

void rlb_image_draw_triangle(Image *dst, const Vector2 *a, const Vector2 *b, const Vector2 *c, const Color *color)
{
    if (!(vertex(a) && vertex(b) && vertex(c))) return;
    dst->mipmaps = 1;
    ImageDrawTriangle(dst, *a, *b, *c, *color);
}

void rlb_image_draw_triangle_gradient(Image *dst, const Vector2 *a, const Vector2 *b, const Vector2 *c, const Color *first, const Color *second, const Color *third)
{
    if (!(vertex(a) && vertex(b) && vertex(c))) return;
    dst->mipmaps = 1;
    ImageDrawTriangleGradient(dst, *a, *b, *c, *first, *second, *third);
}

void rlb_image_draw_triangle_outline(Image *dst, const Vector2 *a, const Vector2 *b, const Vector2 *c, const Color *color)
{
    if (!(vertex(a) && vertex(b) && vertex(c))) return;
    dst->mipmaps = 1;
    ImageDrawTriangleLines(dst, *a, *b, *c, *color);
}

void rlb_image_draw_triangle_fan(Image *dst, const Vector2 *points, size_t count, const Color *color)
{
    if (!path(points, count, true)) return;
    dst->mipmaps = 1;
    ImageDrawTriangleFan(dst, points, (int)count, *color);
}

void rlb_image_draw_triangle_strip(Image *dst, const Vector2 *points, size_t count, const Color *color)
{
    if (!path(points, count, true)) return;
    dst->mipmaps = 1;
    ImageDrawTriangleStrip(dst, points, (int)count, *color);
}

void rlb_image_draw_rectangle_at(Image *dst, int x, int y, int width, int height, const Color *color)
{
    if (!(coordinate(x) && coordinate(y) && width >= 1 && width <= IMG_SIDE && height >= 1 && height <= IMG_SIDE)) return;
    dst->mipmaps = 1;
    ImageDrawRectangle(dst, x, y, width, height, *color);
}

void rlb_image_draw_sized_rectangle(Image *dst, const Vector2 *position, const Vector2 *size, const Color *color)
{
    if (!(point(position) && point(size) && size->x >= 1 && size->y >= 1)) return;
    dst->mipmaps = 1;
    ImageDrawRectangleV(dst, *position, *size, *color);
}

void rlb_image_draw_rectangle(Image *dst, const Rectangle *rect, const Color *color)
{
    if (!box(rect)) return;
    dst->mipmaps = 1;
    ImageDrawRectangleRec(dst, *rect, *color);
}

void rlb_image_draw_rotated_rectangle(Image *dst, const Rectangle *rect, const Vector2 *origin, float rotation, const Color *color)
{
    if (!(box(rect) && point(origin) && isfinite(rotation))) return;
    dst->mipmaps = 1;
    ImageDrawRectanglePro(dst, *rect, *origin, rotation, *color);
}

void rlb_image_draw_rectangle_outline_at(Image *dst, int x, int y, int width, int height, const Color *color)
{
    if (!(coordinate(x) && coordinate(y) && width >= 1 && width <= IMG_SIDE && height >= 1 && height <= IMG_SIDE)) return;
    dst->mipmaps = 1;
    ImageDrawRectangleLines(dst, x, y, width, height, *color);
}

void rlb_image_draw_rectangle_outline(Image *dst, const Rectangle *rect, int thickness, const Color *color)
{
    if (!(box(rect) && thickness > 0 && thickness <= IMG_SIDE)) return;
    dst->mipmaps = 1;
    ImageDrawRectangleLinesEx(dst, *rect, thickness, *color);
}

void rlb_image_draw_rectangle_gradient(Image *dst, const Rectangle *rect, const Color *top_left, const Color *bottom_left, const Color *bottom_right, const Color *top_right)
{
    if (!box(rect)) return;
    dst->mipmaps = 1;
    ImageDrawRectangleGradientEx(dst, *rect, *top_left, *bottom_left, *bottom_right, *top_right);
}

void rlb_image_draw_circle_at(Image *dst, int x, int y, int radius, const Color *color)
{
    if (!(coordinate(x) && coordinate(y) && radius >= 0 && radius <= IMG_SIDE)) return;
    dst->mipmaps = 1;
    ImageDrawCircle(dst, x, y, radius, *color);
}

void rlb_image_draw_circle(Image *dst, const Vector2 *center, int radius, const Color *color)
{
    if (!(point(center) && radius >= 0 && radius <= IMG_SIDE)) return;
    dst->mipmaps = 1;
    ImageDrawCircleV(dst, *center, radius, *color);
}

void rlb_image_draw_circle_outline_at(Image *dst, int x, int y, int radius, const Color *color)
{
    if (!(coordinate(x) && coordinate(y) && radius >= 0 && radius <= IMG_SIDE)) return;
    dst->mipmaps = 1;
    ImageDrawCircleLines(dst, x, y, radius, *color);
}

void rlb_image_draw_circle_outline(Image *dst, const Vector2 *center, int radius, const Color *color)
{
    if (!(point(center) && radius >= 0 && radius <= IMG_SIDE)) return;
    dst->mipmaps = 1;
    ImageDrawCircleLinesV(dst, *center, radius, *color);
}

void rlb_image_draw_circle_gradient(Image *dst, const Vector2 *center, float radius, const Color *inner, const Color *outer)
{
    if (!(point(center) && radius > 0 && radius <= IMG_SIDE)) return;
    dst->mipmaps = 1;
    ImageDrawCircleGradient(dst, *center, radius, *inner, *outer);
}

typedef struct { int x, y, width, height; } PixelRect;

static Rectangle pixels(const PixelRect *rect)
{
    return (Rectangle){ rect->x, rect->y, rect->width, rect->height };
}

int rlb_image_blit(Image *dst, const Image *src, int x, int y, const Color *tint)
{
    if (!coordinate(x) || !coordinate(y)) return IMG_BOUNDS;
    dst->mipmaps = 1;
    ImageDrawImage(dst, *src, x, y, *tint);
    return IMG_OK;
}

int rlb_image_blit_part(Image *dst, const Image *src, const PixelRect *part, int x, int y, const Color *tint)
{
    if (!coordinate(x) || !coordinate(y) || !image_contains(src, part->x, part->y, part->width, part->height))
        return IMG_BOUNDS;
    dst->mipmaps = 1;
    ImageDrawImageRec(dst, *src, pixels(part), (Vector2){ x, y }, *tint);
    return IMG_OK;
}

int rlb_image_blit_scaled(Image *dst, const Image *src, const PixelRect *part, const PixelRect *target, const Color *tint)
{
    if (!coordinate(target->x) || !coordinate(target->y) || !image_contains(src, part->x, part->y, part->width, part->height))
        return IMG_BOUNDS;
    int status = image_size(target->width, target->height);
    if (status) return status;
    IMAGE_TRY(dst->data);
    Image base = *dst;
    base.mipmaps = 1;
    ImageDrawImagePro(&base, *src, pixels(part), pixels(target), (Vector2){0}, 0, *tint);
    return rlb_image_commit(dst, base);
}

int rlb_image_transform(Image *dst, const Image *src, const Vector2 *position, float rotation, float scale, const Color *tint)
{
    if (!point(position) || !isfinite(rotation) || !(scale > 0 && scale <= IMG_SIDE)) return IMG_ARGUMENT;
    dst->mipmaps = 1;
    // ImageDrawImagePro ignores its origin and rotation in raylib 6.2.
    ImageDrawImageEx(dst, *src, *position, rotation, scale, *tint);
    return IMG_OK;
}

static int text_bounds(const char *text, int size, int spacing)
{
    Font font = GetFontDefault();
    if (!font.texture.id || font.baseSize <= 0 || !font.glyphs || !font.recs) return IMG_FONT;
    if (size < 10 || size > IMG_SIDE || spacing < 0 || spacing > IMG_SIDE) return IMG_ARGUMENT;
    Vector2 base = rlb_compat_text_size(font, text, (float)font.baseSize, (float)spacing);
    if (base.x < 1 || base.y < 1) return IMG_SIZE;
    if (base.x > IMG_SIDE || base.y > IMG_SIDE) return IMG_LIMIT;
    Vector2 target = rlb_compat_text_size(font, text, (float)size, (float)spacing);
    float ratio = target.y/base.y;
    if (base.x*ratio > IMG_SIDE || base.y*ratio > IMG_SIDE) return IMG_LIMIT;
    return image_size((int)(base.x*ratio), (int)(base.y*ratio));
}

int rlb_image_text(Image *out, const char *text, int size, int spacing, const Color *color, bool custom)
{
    int status = text_bounds(text, size, custom ? spacing : size/10);
    if (status) return status;
    IMAGE_TRY(NULL);
    Image value = custom ? ImageTextEx(GetFontDefault(), text, (float)size, (float)spacing, *color)
                         : ImageText(text, size, *color);
    return rlb_image_commit(out, value);
}

int rlb_image_label(Image *dst, const char *text, int x, int y, int size, int spacing, const Color *color, bool custom)
{
    int status = text_bounds(text, size, custom ? spacing : 1);
    if (status) return status;
    if (!coordinate(x) || !coordinate(y)) return IMG_BOUNDS;
    IMAGE_TRY(dst->data);
    Image base = *dst;
    base.mipmaps = 1;
    if (custom) ImageDrawTextEx(&base, GetFontDefault(), text, (Vector2){ x, y }, (float)size, (float)spacing, *color);
    else ImageDrawText(&base, text, x, y, size, *color);
    return rlb_image_commit(dst, base);
}
