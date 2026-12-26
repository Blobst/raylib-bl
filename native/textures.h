#ifndef RLB_TEXTURES_H
#define RLB_TEXTURES_H

#include "raylib.h"

enum { TEX_OK, TEX_UNSUPPORTED, TEX_ALLOCATION, TEX_DEVICE, TEX_INCOMPLETE };
enum { MAT_MAP = 14, MAT_CONFLICT, MAT_SHADER, MAT_TRANSFORM };
int rlb_material_prepare(Material *material, int *previous, bool *instanced);
void rlb_material_restore(const Material *material, const int *previous);
#if defined(PLATFORM_MEMORY)
Image rlb_compat_sw_view(Texture texture);
#endif
int rlb_texture_status(void);
bool rlb_texture_option(bool filter, int mode);
void rlb_target_clear(unsigned int id);

void rlb_draw_texture_at(const Texture *texture, int x, int y, const Color *tint);
void rlb_draw_texture(const Texture *texture, const Vector2 *position, const Color *tint);
void rlb_draw_texture_ex(const Texture *texture, const Vector2 *position, float angle, float scale, const Color *tint);
void rlb_draw_texture_region(const Texture *texture, const Rectangle *source, const Vector2 *position, const Color *tint);
void rlb_draw_sprite(const Texture *texture, const Rectangle *source, const Rectangle *dest,
                     const Vector2 *origin, float angle, const Color *tint);
void rlb_draw_patch(const Texture *texture, const NPatchInfo *patch, const Rectangle *dest,
                    const Vector2 *origin, float angle, const Color *tint);
#endif
