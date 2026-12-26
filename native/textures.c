#include "textures.h"
#include "images.h"
#include "rlgl.h"
#if !defined(PLATFORM_MEMORY)
#include "compat/6.2/cubemap.h"
#endif

_Static_assert(sizeof(Texture) == 20 && _Alignof(Texture) == 4 && offsetof(Texture, id) == 0 &&
               offsetof(Texture, width) == 4 && offsetof(Texture, height) == 8 &&
               offsetof(Texture, mipmaps) == 12 && offsetof(Texture, format) == 16, "check NativeTexture");
_Static_assert(sizeof(RenderTexture) == 44 && offsetof(RenderTexture, texture) == 4 &&
               offsetof(RenderTexture, depth) == 24, "check NativeTarget");
_Static_assert(sizeof(NPatchInfo) == 36 && offsetof(NPatchInfo, source) == 0 &&
               offsetof(NPatchInfo, left) == 16 && offsetof(NPatchInfo, top) == 20 &&
               offsetof(NPatchInfo, right) == 24 && offsetof(NPatchInfo, bottom) == 28 &&
               offsetof(NPatchInfo, layout) == 32, "check NativePatch");
_Static_assert(NPATCH_NINE_PATCH == 0 && NPATCH_THREE_PATCH_VERTICAL == 1 && NPATCH_THREE_PATCH_HORIZONTAL == 2 &&
               TEXTURE_FILTER_POINT == 0 && TEXTURE_FILTER_ANISOTROPIC_16X == 5 &&
               TEXTURE_WRAP_REPEAT == 0 && TEXTURE_WRAP_MIRROR_CLAMP == 3 &&
               CUBEMAP_LAYOUT_LINE_VERTICAL == 1 && CUBEMAP_LAYOUT_CROSS_FOUR_BY_THREE == 4,
               "check texture mode codes");

int rlb_texture_upload(const Image *image, int layout, Texture *out)
{
#if defined(PLATFORM_MEMORY)
    // RLSW ignores the level argument and would overwrite the base with the smallest mip.
    if (layout || image->mipmaps > 1) return TEX_UNSUPPORTED;
#endif
    rlb_texture_status();
#if defined(PLATFORM_MEMORY)
    Texture value = LoadTextureFromImage(*image);
#else
    Texture value = layout ? rlb_compat_cubemap(*image, layout) : LoadTextureFromImage(*image);
#endif
    int status = rlb_texture_status();
    if (status || !IsTextureValid(value)) {
        if (value.id) UnloadTexture(value);
        return status ? status : TEX_ALLOCATION;
    }
    *out = value;
    return TEX_OK;
}

void rlb_texture_close(const Texture *texture)
{
    rlDrawRenderBatchActive();
    UnloadTexture(*texture);
}

int rlb_texture_update(const Texture *texture, int x, int y, const Image *image)
{
    rlDrawRenderBatchActive();
    rlb_texture_status();
    if (image->width == texture->width && image->height == texture->height)
        UpdateTexture(*texture, image->data);
    else UpdateTextureRec(*texture, (Rectangle){ x, y, image->width, image->height }, image->data);
    if (texture->mipmaps > 1) {
        Texture updated = *texture;
        GenTextureMipmaps(&updated);
    }
    return rlb_texture_status();
}

int rlb_texture_pixels(const Texture *texture, int x, int y, int width, int height, const Color *pixels)
{
    Image source = { (void *)pixels, width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    return rlb_texture_update(texture, x, y, &source);
}

int rlb_texture_mipmaps(Texture *texture)
{
#if defined(PLATFORM_MEMORY)
    return TEX_UNSUPPORTED;
#else
    rlDrawRenderBatchActive();
    rlb_texture_status();
    Texture result = *texture;
    GenTextureMipmaps(&result);
    int status = rlb_texture_status();
    if (!status) *texture = result;
    return status;
#endif
}

int rlb_texture_configure(const Texture *texture, bool filter, int mode)
{
    if (!rlb_texture_option(filter, mode)) return TEX_UNSUPPORTED;
    rlDrawRenderBatchActive();
    rlb_texture_status();
    if (filter) SetTextureFilter(*texture, mode);
    else SetTextureWrap(*texture, mode);
    return rlb_texture_status();
}

static int copy_readback(Image *out, Image source, bool flip)
{
    IMAGE_TRY(NULL);
    Image value = ImageCopy(source);
    if (flip) ImageFlipVertical(&value);
    return rlb_image_commit(out, value);
}

int rlb_texture_download(const Texture *texture, bool flip, Image *out)
{
    rlDrawRenderBatchActive();
    rlb_texture_status();
#if defined(PLATFORM_MEMORY)
    Image pixels = rlb_compat_sw_view(*texture);
#else
    Image pixels = LoadImageFromTexture(*texture);
#endif
    int status = rlb_texture_status();
    if (!pixels.data) return status ? status : TEX_ALLOCATION;
    if (!status && copy_readback(out, pixels, flip)) status = TEX_ALLOCATION;
#if !defined(PLATFORM_MEMORY)
    UnloadImage(pixels);
#endif
    return status;
}

int rlb_target_open(int width, int height, int format, RenderTexture *out)
{
#if defined(PLATFORM_MEMORY)
    if (format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) return TEX_UNSUPPORTED;
#endif
    rlDrawRenderBatchActive();
    unsigned int parent = rlGetActiveFramebuffer();
    rlb_texture_status();
    RenderTexture target = format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 ? LoadRenderTexture(width, height)
                                                                      : LoadRenderTextureEx(width, height, format);
    int status = rlb_texture_status();
    // IsRenderTextureValid only checks the three numeric handles, not framebuffer completeness.
    if (!status && (!IsRenderTextureValid(target) || !rlFramebufferComplete(target.id))) status = TEX_INCOMPLETE;
    if (!status) {
        rlb_target_clear(target.id);
        status = rlb_texture_status();
    }
    if (status) UnloadRenderTexture(target);
    else *out = target;
    if (parent) rlEnableFramebuffer(parent);
    return status;
}

void rlb_target_close(const RenderTexture *target)
{
    rlDrawRenderBatchActive();
    unsigned int parent = rlGetActiveFramebuffer();
    UnloadRenderTexture(*target);
    if (parent) rlEnableFramebuffer(parent);
}

void rlb_draw_texture_at(const Texture *texture, int x, int y, const Color *tint)
{
    DrawTexture(*texture, x, y, *tint);
}

void rlb_draw_texture(const Texture *texture, const Vector2 *position, const Color *tint)
{
    DrawTextureV(*texture, *position, *tint);
}

void rlb_draw_texture_ex(const Texture *texture, const Vector2 *position, float angle, float scale, const Color *tint)
{
    DrawTextureEx(*texture, *position, angle, scale, *tint);
}

void rlb_draw_texture_region(const Texture *texture, const Rectangle *source, const Vector2 *position, const Color *tint)
{
    DrawTextureRec(*texture, *source, *position, *tint);
}

void rlb_draw_sprite(const Texture *texture, const Rectangle *source, const Rectangle *dest,
                     const Vector2 *origin, float angle, const Color *tint)
{
    DrawTexturePro(*texture, *source, *dest, *origin, angle, *tint);
}

void rlb_draw_patch(const Texture *texture, const NPatchInfo *patch, const Rectangle *dest,
                    const Vector2 *origin, float angle, const Color *tint)
{
    DrawTextureNPatch(*texture, *patch, *dest, *origin, angle, *tint);
}
