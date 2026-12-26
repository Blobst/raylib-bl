// RL-18: ImageAlphaClear multiplies packed channels by 31 or 15 before
// normalizing them. Use the upstream pixel encoder but retain the clear cutoff.
static void rlb_compat_alpha_clear(Image *image, Color color, float threshold)
{
    bool one = image->format == PIXELFORMAT_UNCOMPRESSED_R5G5B5A1;
    if (!one && image->format != PIXELFORMAT_UNCOMPRESSED_R4G4B4A4) {
        ImageAlphaClear(image, color, threshold);
        return;
    }
    unsigned short mask = one ? 1 : 15;
    unsigned short limit = one ? (threshold >= 0.5f) : (unsigned short)(threshold*15);
    if (one) color.a = color.a < 128 ? 0 : 255;
    unsigned short replacement;
    SetPixelColor(&replacement, color, image->format);
    unsigned short *pixels = image->data;
    for (int i = 0; i < image->width*image->height; i++) {
        if ((pixels[i] & mask) <= limit) pixels[i] = replacement;
    }
}
