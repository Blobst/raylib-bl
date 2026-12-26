#include "views.h"
#include <stddef.h>

typedef struct { int x, y, width, height; } ClipRect;

_Static_assert(sizeof(Camera2D) == 24 && _Alignof(Camera2D) == 4 &&
               offsetof(Camera2D, offset) == 0 && offsetof(Camera2D, target) == 8 &&
               offsetof(Camera2D, rotation) == 16 && offsetof(Camera2D, zoom) == 20,
               "unexpected Camera2D");
_Static_assert(sizeof(ClipRect) == 16 && _Alignof(ClipRect) == 4 &&
               offsetof(ClipRect, x) == 0 && offsetof(ClipRect, y) == 4 &&
               offsetof(ClipRect, width) == 8 && offsetof(ClipRect, height) == 12,
               "unexpected ClipRect");

_Static_assert(sizeof(Matrix) == 64 && _Alignof(Matrix) == 4 &&
               offsetof(Matrix, m0) == 0 && offsetof(Matrix, m4) == 4 &&
               offsetof(Matrix, m8) == 8 && offsetof(Matrix, m12) == 12 &&
               offsetof(Matrix, m1) == 16 && offsetof(Matrix, m5) == 20 &&
               offsetof(Matrix, m9) == 24 && offsetof(Matrix, m13) == 28 &&
               offsetof(Matrix, m2) == 32 && offsetof(Matrix, m6) == 36 &&
               offsetof(Matrix, m10) == 40 && offsetof(Matrix, m14) == 44 &&
               offsetof(Matrix, m3) == 48 && offsetof(Matrix, m7) == 52 &&
               offsetof(Matrix, m11) == 56 && offsetof(Matrix, m15) == 60,
               "unexpected Matrix");

_Static_assert(sizeof(View) == 68 && offsetof(View, space) == 24, "check NativeView");
static View active_view;
static ClipRect active_clip;

void rlb_camera_matrix(const Camera2D *camera, Matrix *matrix)
{
    *matrix = GetCameraMatrix2D(*camera);
}

void rlb_world_to_screen(const Camera2D *camera, const Vector2 *world, Vector2 *screen)
{
    *screen = GetWorldToScreen2D(*world, *camera);
}

void rlb_screen_to_world(const Camera2D *camera, const Vector2 *screen, Vector2 *world)
{
    *world = GetScreenToWorld2D(*screen, *camera);
}

static void suspend_view(void)
{
    if (active_view.space.fovy != 0.0f) EndMode3D();
    else if (active_view.flat.zoom != 0.0f) EndMode2D();
    active_view = (View){ 0 };
}

static void resume_view(View view)
{
    active_view = view;
    if (view.space.fovy != 0.0f) BeginMode3D(view.space);
    else if (view.flat.zoom != 0.0f) BeginMode2D(view.flat);
}

void rlb_view_flat(const Camera2D *camera, View *previous)
{
    *previous = active_view;
    suspend_view();
    resume_view((View){ .flat = *camera });
}

bool rlb_view_space(const Camera3D *camera, View *previous)
{
    if (GetRenderWidth() <= 0 || GetRenderHeight() <= 0) return false;
    *previous = active_view;
    suspend_view();
    resume_view((View){ .space = *camera });
    return true;
}

void rlb_view_end(const View *previous)
{
    suspend_view();
    resume_view(*previous);
}

bool rlb_clip_bounds(ClipRect *bounds)
{
    if (active_clip.width > 0) {
        *bounds = active_clip;
        return true;
    }
    *bounds = (ClipRect){ 0, 0, GetRenderWidth(), GetRenderHeight() };
    return false;
}

void rlb_begin_clip(const ClipRect *rect)
{
    active_clip = *rect;
    BeginScissorMode(rect->x, rect->y, rect->width, rect->height);
}

void rlb_end_clip(void)
{
    EndScissorMode();
    active_clip = (ClipRect){ 0 };
}

typedef struct { RenderTexture target; View view; ClipRect clip; } RenderPass;
static RenderTexture active_target;
_Static_assert(sizeof(RenderPass) == 128 && offsetof(RenderPass, view) == 44 &&
               offsetof(RenderPass, clip) == 112, "check NativePass");

void rlb_target_push(unsigned int id, Texture *color, RenderPass *previous)
{
    *previous = (RenderPass){ active_target, active_view, active_clip };
    if (active_clip.width > 0) rlb_end_clip();
    suspend_view();
    active_target = (RenderTexture){ .id = id, .texture = *color };
    BeginTextureMode(active_target);
}

void rlb_target_pop(const RenderPass *previous)
{
    // EndTextureMode resets to the main framebuffer, not a nested parent target.
    EndTextureMode();
    active_target = previous->target;
    if (active_target.id) BeginTextureMode(active_target);
    resume_view(previous->view);
    if (previous->clip.width > 0) rlb_begin_clip(&previous->clip);
}

void rlb_shapes_texture(Texture *texture, Rectangle *source)
{
    *texture = GetShapesTexture();
    *source = GetShapesTextureRectangle();
}

void rlb_set_shapes_texture(const Texture *texture, const Rectangle *source)
{
    SetShapesTexture(*texture, *source);
}

void rlb_billboard(const Texture *texture, const Vector3 *position, float height, const Color *tint)
{
    DrawBillboard(active_view.space, *texture, *position, height, *tint);
}

void rlb_billboard_region(const Texture *texture, const Rectangle *source, const Vector3 *position,
                          const Vector2 *size, const Color *tint)
{
    DrawBillboardRec(active_view.space, *texture, *source, *position, *size, *tint);
}

void rlb_billboard_pro(const Texture *texture, const Rectangle *source, const Vector3 *position,
                       const Vector3 *up, const Vector2 *size, const Vector2 *origin, float rotation, const Color *tint)
{
    DrawBillboardPro(active_view.space, *texture, *source, *position, *up, *size, *origin, rotation, *tint);
}
