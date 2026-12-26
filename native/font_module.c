#include "fonts.h"
#include "images.h"
#include "config.h"
#include <string.h>
#include <stdlib.h>

// 6.2 assumes all intermediate allocations succeed. Guard only CPU preparation;
// default-font startup, uploads and renderer callbacks must stay outside recovery.
#undef RL_MALLOC
#undef RL_CALLOC
#undef RL_FREE
#undef TRACELOG
#define RL_MALLOC(n) rlb_image_alloc(1, n, false)
#define RL_CALLOC(n, size) rlb_image_alloc(n, size, true)
#define RL_FREE rlb_image_free
#define TRACELOG(level, ...) do { if (!rlb_image_active()) TraceLog(level, __VA_ARGS__); } while (0)
#include "rtext.c"
#include "compat/6.2/bitmap.inc"
#include "compat/6.2/text.inc"

_Static_assert(sizeof(NativeFont) == 56 && offsetof(NativeFont, group) == 48 &&
               offsetof(Font, baseSize) == 0 && offsetof(Font, glyphCount) == 4 &&
               offsetof(Font, glyphPadding) == 8 && offsetof(Font, texture) == 12 &&
               offsetof(Font, recs) == 32 && offsetof(Font, glyphs) == 40, "check NativeFont");
_Static_assert(sizeof(TextStyle) == 12 && offsetof(TextStyle, line_spacing) == 8 &&
               sizeof(RlbGlyph) == 36 && offsetof(RlbGlyph, source) == 20, "check TextStyle and RlbGlyph");
_Static_assert(FONT_DEFAULT == 0 && FONT_BITMAP == 1 && FONT_SDF == 2, "check Font.Raster");

enum { NO_GLYPHS = 11, BAD_CODEPOINT, BAD_GRID };

static unsigned int read16(const unsigned char *p) { return ((unsigned)p[0] << 8) | p[1]; }
static unsigned int read32(const unsigned char *p) { return (read16(p) << 16) | read16(p + 2); }

// stb_truetype has no length parameter. Catch truncated files before passing trusted assets to it.
static bool font_directory(const unsigned char *bytes, size_t n)
{
    if (n < 12 || (read32(bytes) != 0x00010000 && memcmp(bytes, "OTTO", 4) && memcmp(bytes, "true", 4))) return false;
    unsigned count = read16(bytes + 4);
    if (!count || count > (n - 12)/16) return false;
    for (unsigned i = 0; i < count; i++) {
        const unsigned char *entry = bytes + 12 + i*16;
        size_t offset = read32(entry + 8), length = read32(entry + 12);
        if (offset > n || length > n - offset) return false;
    }
    return true;
}

static int commit_font(NativeFont *out, Image *pixels, Font font, Image atlas)
{
    if (!IsFontValid(font) || !IsImageValid(atlas)) return rlb_image_end(IMG_DECODE, NULL);
    if (image_size(atlas.width, atlas.height)) return rlb_image_end(IMG_LIMIT, NULL);
    *pixels = atlas;
    *out = (NativeFont){ font, rlb_group_commit(atlas.data) };
    return IMG_OK;
}

int rlb_font_prepare(NativeFont *out, Image *pixels, const unsigned char *bytes, size_t n,
                     int size, const int *points, size_t count, int mode)
{
    if (n > IMG_BYTES) return IMG_LIMIT;
    if (!font_directory(bytes, n)) return IMG_DECODE;
    IMAGE_TRY(NULL);
    Font font = { .baseSize = size, .glyphPadding = FONT_TTF_DEFAULT_CHARS_PADDING };
    font.glyphs = LoadFontData(bytes, (int)n, size, count ? points : NULL, (int)count, mode, &font.glyphCount);
    if (!font.glyphs || !font.glyphCount) return rlb_image_end(NO_GLYPHS, NULL);
    int row = size;
    int64_t width = 0;
    for (int i = 0; i < font.glyphCount; i++) {
        Image g = font.glyphs[i].image;
        if (g.height > row) row = g.height;
        width += g.width + 2*font.glyphPadding;
    }
    if (width*(row + 2*font.glyphPadding) > IMG_PIXELS) return rlb_image_end(IMG_LIMIT, NULL);
    Image atlas = GenImageFontAtlas(font.glyphs, &font.recs, font.glyphCount, size, font.glyphPadding, 0);
    if (image_size(atlas.width, atlas.height)) return rlb_image_end(IMG_LIMIT, NULL);
    for (int i = 0; i < font.glyphCount; i++) {
        GlyphInfo *g = font.glyphs + i;
        UnloadImage(g->image);
        Rectangle r = font.recs[i];
        g->image = r.width && r.height ? ImageFromImage(atlas, r) : (Image){ 0 };
    }
    return commit_font(out, pixels, font, atlas);
}

int rlb_font_bitmap(NativeFont *out, Image *pixels, const Image *source, const Color *key, int first)
{
    IMAGE_TRY(NULL);
    Image atlas = { 0 };
    Font font = rlb_compat_bitmap(*source, *key, first, &atlas);
    if (!font.glyphCount) return rlb_image_end(BAD_GRID, NULL);
    int last = first + font.glyphCount - 1;
    if (last > 0x10ffff || (first < 0xd800 && last >= 0xd800)) return rlb_image_end(BAD_CODEPOINT, NULL);
    return commit_font(out, pixels, font, atlas);
}

bool rlb_font_default(NativeFont *out)
{
    Font font = GetFontDefault();
    if (!IsFontValid(font) || !IsTextureValid(font.texture)) return false;
    *out = (NativeFont){ font, NULL };
    return true;
}

void rlb_font_glyph(const NativeFont *data, int codepoint, RlbGlyph *out)
{
    Font font = data->font;
    int index = GetGlyphIndex(font, codepoint);
    GlyphInfo info = GetGlyphInfo(font, codepoint);
    Rectangle rec = GetGlyphAtlasRec(font, codepoint);
    *out = (RlbGlyph){ index, info.value, info.offsetX, info.offsetY,
                     info.advanceX ? info.advanceX : (int)rec.width, rec };
}

Vector2 rlb_font_measure(const NativeFont *font, const char *text, const TextStyle *style)
{
    return rlb_compat_measure(font->font, text, NULL, 0, style->size, style->spacing, style->line_spacing);
}

Vector2 rlb_font_measure_points(const NativeFont *font, const int *points, size_t n, const TextStyle *style)
{
    return rlb_compat_measure(font->font, NULL, points, n, style->size, style->spacing, style->line_spacing);
}

void rlb_font_draw(const NativeFont *font, const char *text, const Vector2 *position,
                   const TextStyle *style, const Color *color)
{
    int previous = textLineSpacing;
    SetTextLineSpacing(style->line_spacing);
    DrawTextEx(font->font, text, *position, style->size, style->spacing, *color);
    SetTextLineSpacing(previous);
}

void rlb_font_rotate(const NativeFont *font, const char *text, const Vector2 *position,
                     const Vector2 *origin, float angle, const TextStyle *style, const Color *color)
{
    int previous = textLineSpacing;
    SetTextLineSpacing(style->line_spacing);
    DrawTextPro(font->font, text, *position, *origin, angle, style->size, style->spacing, *color);
    SetTextLineSpacing(previous);
}

void rlb_font_draw_point(const NativeFont *font, int codepoint, const Vector2 *position, float size, const Color *color)
{
    DrawTextCodepoint(font->font, codepoint, *position, size, *color);
}

void rlb_font_draw_points(const NativeFont *font, const int *points, size_t n, const Vector2 *position,
                          const TextStyle *style, const Color *color)
{
    int previous = textLineSpacing;
    SetTextLineSpacing(style->line_spacing);
    DrawTextCodepoints(font->font, points, (int)n, *position, style->size, style->spacing, *color);
    SetTextLineSpacing(previous);
}

int rlb_font_image(const NativeFont *font, const char *text, int spacing, const Color *color, Image *out)
{
    Vector2 bounds = rlb_compat_text_size(font->font, text, (float)font->font.baseSize, (float)spacing);
    if (bounds.x > IMG_SIDE || bounds.y > IMG_SIDE) return IMG_LIMIT;
    int status = image_size((int)bounds.x, (int)bounds.y);
    if (status) return status;
    IMAGE_TRY(NULL);
    return rlb_image_commit(out, ImageTextEx(font->font, text, (float)font->font.baseSize, (float)spacing, *color));
}

void rlb_font_data_close(const NativeFont *font)
{
    rlb_group_release(font->group);
}
