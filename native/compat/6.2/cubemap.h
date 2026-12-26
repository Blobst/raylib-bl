#include <stdlib.h>
#include <string.h>

// RL-26: LoadTextureCubemap blends the faces onto magenta. Pack validated
// single-level images in raylib 6.2 face order without changing their alpha.
static Texture rlb_compat_cubemap(Image image, int layout)
{
    static const int columns[] = { 0, 1, 6, 3, 4 };
    static const int tiles[][6] = {
        [CUBEMAP_LAYOUT_LINE_HORIZONTAL] = { 0, 1, 2, 3, 4, 5 },
        [CUBEMAP_LAYOUT_CROSS_THREE_BY_FOUR] = { 4, 10, 1, 7, 3, 5 },
        [CUBEMAP_LAYOUT_CROSS_FOUR_BY_THREE] = { 6, 4, 1, 9, 5, 7 },
    };
    int cols = columns[layout];
    int size = image.width/cols;
    unsigned char *faces = NULL;
    if (layout != CUBEMAP_LAYOUT_LINE_VERTICAL) {
        size_t row = GetPixelDataSize(size, 1, image.format);
        faces = malloc(row*size*6);
        if (!faces) return (Texture){0};
        for (int i = 0; i < 6; i++) {
            int tile = tiles[layout][i];
            size_t offset = (tile/cols*size*cols + tile%cols)*row;
            for (int y = 0; y < size; y++) {
                memcpy(faces + (i*size + y)*row, (unsigned char *)image.data + offset + y*cols*row, row);
            }
        }
    }
    unsigned id = rlLoadTextureCubemap(faces ? faces : image.data, size, image.format, 1);
    free(faces);
    return (Texture){id, size, size, 1, image.format};
}
