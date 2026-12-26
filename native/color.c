#include "color.h"
#include <stddef.h>

_Static_assert(sizeof(Vector3) == 12 && _Alignof(Vector3) == 4 &&
               offsetof(Vector3, x) == 0 && offsetof(Vector3, y) == 4 &&
               offsetof(Vector3, z) == 8, "unexpected HSV layout");
_Static_assert(sizeof(Vector4) == 16 && _Alignof(Vector4) == 4 &&
               offsetof(Vector4, x) == 0 && offsetof(Vector4, y) == 4 &&
               offsetof(Vector4, z) == 8 && offsetof(Vector4, w) == 12, "unexpected RGBA layout");

bool rlb_color_equal(const Color *a, const Color *b) { return ColorIsEqual(*a, *b); }
Color rlb_fade(const Color *color, float alpha) { return Fade(*color, alpha); }
unsigned int rlb_color_hex(const Color *color) { return (unsigned int)ColorToInt(*color); }
Vector4 rlb_color_normalized(const Color *color) { return ColorNormalize(*color); }
Color rlb_color_from_normalized(const Vector4 *rgba) { return ColorFromNormalized(*rgba); }
Vector3 rlb_color_hsv(const Color *color) { return ColorToHSV(*color); }
Color rlb_color_tint_scalar(unsigned char r, unsigned char g, unsigned char b, unsigned char a,
                            const Color *tint)
{
    return ColorTint((Color){ r, g, b, a }, *tint);
}
Color rlb_color_brightness(const Color *color, float factor) { return ColorBrightness(*color, factor); }
Color rlb_color_contrast(const Color *color, float factor) { return ColorContrast(*color, factor); }
Color rlb_color_alpha(const Color *color, float alpha) { return ColorAlpha(*color, alpha); }
Color rlb_color_blend_scalar(const Color *dst, unsigned char r, unsigned char g, unsigned char b,
                             unsigned char a, const Color *tint)
{
    return ColorAlphaBlend(*dst, (Color){ r, g, b, a }, *tint);
}
Color rlb_color_lerp(const Color *a, const Color *b, float factor) { return ColorLerp(*a, *b, factor); }
