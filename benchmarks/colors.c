#include "color.h"
#include "measure.h"

static const Color dst = { 37, 173, 233, 209 }, tint = { 149, 211, 79, 231 };

static uint64_t tint_red(uint64_t count)
{
    Color src = { 0, 107, 211, 149 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
        src.r = (unsigned char)i;
#ifdef USE_ADAPTER
        Color c = rlb_color_tint_scalar(src.r, src.g, src.b, src.a, &tint);
#else
        Color c = ColorTint(src, tint);
#endif
        hits += c.r > c.g;
    }
    return hits;
}

static uint64_t blend_alpha(uint64_t count)
{
    Color src = { 251, 107, 211, 0 };
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
        src.a = (unsigned char)i;
#ifdef USE_ADAPTER
        Color c = rlb_color_blend_scalar(&dst, src.r, src.g, src.b, src.a, &tint);
#else
        Color c = ColorAlphaBlend(dst, src, tint);
#endif
        hits += c.r > c.b;
    }
    return hits;
}

int main(void)
{
    measure("tint_red", tint_red);
    measure("blend_alpha", blend_alpha);
}
