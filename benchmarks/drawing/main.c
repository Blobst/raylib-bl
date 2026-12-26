#include "raylib.h"
#include <inttypes.h>
#include <time.h>
#include <stdlib.h>
#include <stdio.h>

#include "batch.h"
#ifdef USE_ADAPTER
#include "shapes.h"
#include "textures.h"
#include "fonts.h"
#include "views.h"
#endif

static const Color color = { 170, 41, 95, 222 };
static const Vector2 b = { 11.0f, 48.0f }, c = { 25.0f, 41.0f };

static uint64_t now_ns(void)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time)) exit(EXIT_FAILURE);
    return (uint64_t)time.tv_sec*1000000000 + time.tv_nsec;
}

static void measure(const char *name, void (*run)(void))
{
    uint64_t warm = 0, result = 0, elapsed = 0;
    for (int i = 0; i < WARMUP_BATCHES; i++) {
        run();
        warm = bench_flush(i == WARMUP_BATCHES - 1);
        if (!warm) exit(EXIT_FAILURE);
    }
    for (int i = 0; i < MEASURED_BATCHES; i++) {
        uint64_t start = now_ns();
        run();
        elapsed += now_ns() - start;
        result = bench_flush(i == MEASURED_BATCHES - 1);
        if (!result) exit(EXIT_FAILURE);
    }
    printf("%s %d %d %" PRIu64 " %" PRIu64 " %" PRIu64 "\n",
           name, SWEEP*WARMUP_BATCHES, SWEEP*MEASURED_BATCHES, warm, result, elapsed);
}

static void pixel(void)
{
    Vector2 a = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_pixel(&a, &color);
#else
        DrawPixelV(a, color);
#endif
        a.x += 1.0f;
    }
}

static void line(void)
{
    Vector2 a = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_line(&a, &b, &color);
#else
        DrawLineV(a, b, color);
#endif
        a.x += 1.0f;
    }
}

static void thick_line(void)
{
    Vector2 a = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_thick_line_f32(a.x, a.y, b.x, b.y, 2.5f, &color);
#else
        DrawLineEx(a, b, 2.5f, color);
#endif
        a.x += 1.0f;
    }
}

static void rectangle(void)
{
    Rectangle a = { 0.25f, 8.5f, 19.0f, 7.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_rectangle(&a, &color);
#else
        DrawRectangleRec(a, color);
#endif
        a.x += 1.0f;
    }
}

static void rectangle_outline(void)
{
    Rectangle a = { 0.25f, 8.5f, 19.0f, 7.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_rectangle_outline(&a, 1.5f, &color);
#else
        DrawRectangleLinesEx(a, 1.5f, color);
#endif
        a.x += 1.0f;
    }
}

static void triangle(void)
{
    Vector2 a = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_triangle_f32(a.x, a.y, b.x, b.y, c.x, c.y, &color);
#else
        DrawTriangle(a, b, c, color);
#endif
        a.x += 1.0f;
    }
}

static void triangle_outline(void)
{
    Vector2 a = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_triangle_outline(&a, &b, &c, &color);
#else
        DrawTriangleLines(a, b, c, color);
#endif
        a.x += 1.0f;
    }
}

static void circle(void)
{
    Vector2 a = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_circle(&a, 4.5f, &color);
#else
        DrawCircleV(a, 4.5f, color);
#endif
        a.x += 1.0f;
    }
}

static void circle_outline(void)
{
    Vector2 a = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_circle_outline(&a, 4.5f, &color);
#else
        DrawCircleLinesV(a, 4.5f, color);
#endif
        a.x += 1.0f;
    }
}

static void ellipse(void)
{
    Vector2 a = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_ellipse(&a, 6.5f, 4.5f, &color);
#else
        DrawEllipseV(a, 6.5f, 4.5f, color);
#endif
        a.x += 1.0f;
    }
}

static void ellipse_outline(void)
{
    Vector2 a = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_ellipse_outline(&a, 6.5f, 4.5f, &color);
#else
        DrawEllipseLinesV(a, 6.5f, 4.5f, color);
#endif
        a.x += 1.0f;
    }
}

static Texture atlas;

static void texture(void)
{
    Vector2 position = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_draw_texture(&atlas, &position, &color);
#else
        DrawTextureV(atlas, position, color);
#endif
        position.x += 1.0f;
    }
}

static void sprite(void)
{
    Rectangle source = { 12, 3, -8, 13 }, dest = { 0.25f, 8.5f, 20, 26 };
    Vector2 origin = { 10, 13 };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_draw_sprite(&atlas, &source, &dest, &origin, 25.0f, &color);
#else
        DrawTexturePro(atlas, source, dest, origin, 25.0f, color);
#endif
        dest.x += 1.0f;
    }
}

#ifdef USE_ADAPTER
static NativeFont face;
#else
static Font face;
#endif

static void glyph(void)
{
    Vector2 position = { 0.25f, 8.5f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_font_draw_point(&face, 65, &position, 18.5f, &color);
#else
        DrawTextCodepoint(face, 65, position, 18.5f, color);
#endif
        position.x += 1.0f;
    }
}

static const Camera3D camera = { { 7, 3, 10 }, { 0 }, { 0, 1, 0 }, 45, CAMERA_PERSPECTIVE };
static const Rectangle region = { 20, 3, -8, 13 };
static const Vector2 size = { 5, 6.5f };

static void billboard(void)
{
    Vector3 position = { 0.25f, 8.5f, -3.25f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_billboard(&atlas, &position, 6.5f, &color);
#else
        DrawBillboard(camera, atlas, position, 6.5f, color);
#endif
        position.x += 1.0f;
    }
}

static void billboard_region(void)
{
    Vector3 position = { 0.25f, 8.5f, -3.25f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_billboard_region(&atlas, &region, &position, &size, &color);
#else
        DrawBillboardRec(camera, atlas, region, position, size, color);
#endif
        position.x += 1.0f;
    }
}

static void billboard_pro(void)
{
    Vector3 position = { 0.25f, 8.5f, -3.25f };
    const Vector2 origin = { 2.5f, 0.75f };
    for (int i = 0; i < SWEEP; i++) {
#ifdef USE_ADAPTER
        rlb_billboard_pro(&atlas, &region, &position, &camera.up, &size, &origin, 25.0f, &color);
#else
        DrawBillboardPro(camera, atlas, region, position, camera.up, size, origin, 25.0f, color);
#endif
        position.x += 1.0f;
    }
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    bench_hidden();
    InitWindow(64, 64, "Drawing benchmark");
    if (!IsWindowReady() || !IsWindowHidden()) return EXIT_FAILURE;
    Image pixels = GenImageColor(32, 16, WHITE);
    atlas = LoadTextureFromImage(pixels);
    UnloadImage(pixels);
    if (!IsTextureValid(atlas)) return EXIT_FAILURE;
#ifdef USE_ADAPTER
    if (!rlb_font_default(&face)) return EXIT_FAILURE;
#else
    face = GetFontDefault();
#endif
    BeginDrawing();
    bench_begin();
    measure("pixel", pixel);
    measure("line", line);
    measure("thick_line", thick_line);
    measure("rectangle", rectangle);
    measure("rectangle_outline", rectangle_outline);
    measure("triangle", triangle);
    measure("triangle_outline", triangle_outline);
    measure("circle", circle);
    measure("circle_outline", circle_outline);
    measure("ellipse", ellipse);
    measure("ellipse_outline", ellipse_outline);
    measure("texture", texture);
    measure("sprite", sprite);
    measure("glyph", glyph);
#ifdef USE_ADAPTER
    View previous;
    if (!rlb_view_space(&camera, &previous)) return EXIT_FAILURE;
#else
    BeginMode3D(camera);
#endif
    measure("billboard", billboard);
    measure("billboard_region", billboard_region);
    measure("billboard_pro", billboard_pro);
#ifdef USE_ADAPTER
    rlb_view_end(&previous);
#else
    EndMode3D();
#endif
    bench_end();
    EndDrawing();
    UnloadTexture(atlas);
    CloseWindow();
    return 0;
}
