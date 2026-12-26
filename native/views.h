#ifndef RLB_VIEWS_H
#define RLB_VIEWS_H

#include "raylib.h"

typedef struct { Camera2D flat; Camera3D space; } View;
bool rlb_view_space(const Camera3D *camera, View *previous);
void rlb_view_end(const View *previous);
void rlb_billboard(const Texture *texture, const Vector3 *position, float height, const Color *tint);
void rlb_billboard_region(const Texture *texture, const Rectangle *source, const Vector3 *position,
                          const Vector2 *size, const Color *tint);
void rlb_billboard_pro(const Texture *texture, const Rectangle *source, const Vector3 *position,
                       const Vector3 *up, const Vector2 *size, const Vector2 *origin, float rotation, const Color *tint);

#endif
