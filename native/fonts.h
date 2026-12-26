#ifndef RLB_FONTS_H
#define RLB_FONTS_H

#include "raylib.h"

Vector2 rlb_compat_text_size(Font font, const char *text, float size, float spacing);

typedef struct { Font font; void *group; } NativeFont;
typedef struct { float size, spacing; int line_spacing; } TextStyle;
typedef struct { int index, codepoint, offset_x, offset_y, advance; Rectangle source; } RlbGlyph;

bool rlb_font_default(NativeFont *out);
void rlb_font_draw_point(const NativeFont *font, int codepoint, const Vector2 *position, float size, const Color *color);
#endif
