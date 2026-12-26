// RL-28: bounded CPU-only adaptation of raylib 6.2 LoadFontFromImage (zlib).
// The upstream scan can cross the image or the 256-entry table before upload.
static Font rlb_compat_bitmap(Image image, Color key, int first, Image *atlas)
{
    Color *pixels = LoadImageColors(image);
    int count = image.width*image.height;
    int start = 0;
    while (start < count && ColorIsEqual(pixels[start], key)) start++;
    if (start == count) return (Font){0};
    int dx = start%image.width, dy = start/image.width;
    if (!dx || !dy) return (Font){0};
    int height = 1;
    while (dy + height < image.height && !ColorIsEqual(pixels[start + height*image.width], key)) height++;

    Rectangle cells[256];
    int n = 0;
    for (int y = dy; y < image.height; y += height + dy) {
        Color *row = pixels + y*image.width;
        for (int x = dx; x < image.width && !ColorIsEqual(row[x], key); x += dx) {
            if (n == 256 || y > image.height - height) return (Font){0};
            int left = x;
            while (x < image.width && !ColorIsEqual(row[x], key)) x++;
            cells[n++] = (Rectangle){left, y, x - left, height};
        }
    }
    for (int i = 0; i < count; i++) if (ColorIsEqual(pixels[i], key)) pixels[i] = BLANK;
    *atlas = (Image){pixels, image.width, image.height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Font font = { .baseSize = height, .glyphCount = n };
    font.recs = RL_MALLOC(n*sizeof(Rectangle));
    memcpy(font.recs, cells, n*sizeof(Rectangle));
    font.glyphs = RL_CALLOC(n, sizeof(GlyphInfo));
    for (int i = 0; i < n; i++) {
        font.glyphs[i].value = first + i;
        font.glyphs[i].advanceX = (int)cells[i].width;
        font.glyphs[i].image = ImageFromImage(*atlas, cells[i]);
    }
    return font;
}
