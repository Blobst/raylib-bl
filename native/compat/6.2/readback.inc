// SW-09: glGetTexImage is a stub on RLSW. Borrow only until ImageCopy,
// after the batch flush and with the exact dimensions and pixel format.
Image rlb_compat_sw_view(Texture texture)
{
    sw_texture_t *tex = sw_pool_get(&RLSW.texturePool, texture.id);
    if (!sw_is_texture_complete(tex) || tex->width != texture.width || tex->height != texture.height)
        return (Image){0};
    unsigned int internal, channels, type;
    rlGetGlTextureFormats(texture.format, &internal, &channels, &type);
    if (!internal || tex->format != sw_pixel_get_format(channels, type)) return (Image){0};
    return (Image){tex->pixels, tex->width, tex->height, 1, texture.format};
}
