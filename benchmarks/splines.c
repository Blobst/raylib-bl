#include "raylib.h"
#include "measure.h"

#ifdef USE_ADAPTER
#include "shapes.h"
#endif

static const Vector2 start = {12.25f, 135.5f}, first = {76.25f, 87.75f};
static const Vector2 second = {142.5f, 169.5f}, end = {182.5f, 46.25f};

static inline Vector2 quadratic(const Vector2 *control, float t)
{
#ifdef USE_ADAPTER
    return rlb_sample_quadratic_v2(&start, control, &end, t);
#else
    return GetSplinePointBezierQuadratic(start, *control, end, t);
#endif
}

static inline Vector2 cubic(const Vector2 *control, float t)
{
#ifdef USE_ADAPTER
    return rlb_sample_cubic_v2(&start, control, &second, &end, t);
#else
    return GetSplinePointBezierCubic(start, *control, second, end, t);
#endif
}

static uint64_t linear_t(uint64_t count)
{
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
        float t = (float)(i & 255)/256.0f;
#ifdef USE_ADAPTER
        Vector2 p = rlb_sample_linear_v2(&start, &end, t);
#else
        Vector2 p = GetSplinePointLinear(start, end, t);
#endif
        hits += p.x >= p.y;
    }
    return hits;
}

static uint64_t basis_t(uint64_t count)
{
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
        float t = (float)(i & 255)/256.0f;
#ifdef USE_ADAPTER
        Vector2 p = rlb_sample_basis_v2(&start, &first, &end, &second, t);
#else
        Vector2 p = GetSplinePointBasis(start, first, end, second, t);
#endif
        hits += p.x >= p.y;
    }
    return hits;
}

static uint64_t catmull_rom_t(uint64_t count)
{
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
        float t = (float)(i & 255)/256.0f;
#ifdef USE_ADAPTER
        Vector2 p = rlb_sample_catmull_rom_v2(&start, &first, &end, &second, t);
#else
        Vector2 p = GetSplinePointCatmullRom(start, first, end, second, t);
#endif
        hits += p.x >= p.y;
    }
    return hits;
}

static uint64_t quadratic_t(uint64_t count)
{
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
        Vector2 p = quadratic(&first, (float)(i & 255)/256.0f);
        hits += p.x >= p.y;
    }
    return hits;
}

static uint64_t cubic_t(uint64_t count)
{
    uint64_t hits = 0;
    for (uint64_t i = 0; i < count; i++) {
        Vector2 p = cubic(&first, (float)(i & 255)/256.0f);
        hits += p.x >= p.y;
    }
    return hits;
}

static uint64_t quadratic_control(uint64_t count)
{
    uint64_t hits = 0;
    Vector2 control = first;
    for (uint64_t i = 0; i < count; i++) {
        control.x = (float)(i & 255);
        Vector2 p = quadratic(&control, 0.5f);
        hits += p.x >= p.y;
    }
    return hits;
}

static uint64_t cubic_control(uint64_t count)
{
    uint64_t hits = 0;
    Vector2 control = first;
    for (uint64_t i = 0; i < count; i++) {
        control.x = (float)(i & 255);
        Vector2 p = cubic(&control, 0.5f);
        hits += p.x >= p.y;
    }
    return hits;
}

int main(void)
{
    measure("linear_t", linear_t);
    measure("basis_t", basis_t);
    measure("catmull_rom_t", catmull_rom_t);
    measure("quadratic_t", quadratic_t);
    measure("cubic_t", cubic_t);
    measure("quadratic_control", quadratic_control);
    measure("cubic_control", cubic_control);
    return 0;
}
