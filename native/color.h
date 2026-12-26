#ifndef RLB_COLOR_H
#define RLB_COLOR_H

#include "raylib.h"

bool rlb_color_equal(const Color *a, const Color *b);
Color rlb_fade(const Color *color, float alpha);
unsigned int rlb_color_hex(const Color *color);
Vector4 rlb_color_normalized(const Color *color);
Color rlb_color_from_normalized(const Vector4 *rgba);
Vector3 rlb_color_hsv(const Color *color);
Color rlb_color_tint_scalar(unsigned char r, unsigned char g, unsigned char b, unsigned char a,
                            const Color *tint);
Color rlb_color_brightness(const Color *color, float factor);
Color rlb_color_contrast(const Color *color, float factor);
Color rlb_color_alpha(const Color *color, float alpha);
Color rlb_color_blend_scalar(const Color *dst, unsigned char r, unsigned char g, unsigned char b,
                             unsigned char a, const Color *tint);
Color rlb_color_lerp(const Color *a, const Color *b, float factor);

#endif
