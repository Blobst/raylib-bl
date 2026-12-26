#include "raylib.h"
#include "rlgl.h"
#include "batch.h"
#include <string.h>

static rlRenderBatch batch;

void bench_hidden(void)
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN | FLAG_WINDOW_UNFOCUSED);
}

void bench_begin(void)
{
    batch = rlLoadRenderBatch(1, 8192);
    rlSetRenderBatchActive(&batch);
}

void bench_end(void)
{
    rlSetRenderBatchActive(NULL);
    rlUnloadRenderBatch(batch);
}

uint64_t bench_flush(bool validate)
{
    const rlDrawCall draw = batch.draws[0];
    if (batch.drawCounter != 1 || draw.vertexCount < 2*SWEEP || draw.vertexCount % SWEEP) {
        rlDrawRenderBatchActive();
        return 0;
    }
    uint64_t signature = draw.vertexCount;
    if (validate) {
        const rlVertexBuffer *buffer = &batch.vertexBuffer[batch.currentBuffer];
        for (int i = 0; i < draw.vertexCount; i++) {
            uint64_t xy, uv;
            uint32_t z, rgba;
            memcpy(&xy, &buffer->vertices[3*i], sizeof(xy));
            memcpy(&z, &buffer->vertices[3*i + 2], sizeof(z));
            memcpy(&uv, &buffer->texcoords[2*i], sizeof(uv));
            memcpy(&rgba, &buffer->colors[4*i], sizeof(rgba));
            signature = (((signature*31 + xy)*31 + z)*31 + uv)*31 + rgba;
        }
    }
    rlDrawRenderBatchActive();
    return signature;
}
