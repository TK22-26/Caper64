#include "common.h"
#include "sdk/audio.h"

void *allocate_audio_block(const char *file, s32 line, AudioHeap *heap, s32 count, s32 size)
{
    u8 *result = NULL;
    s32 length = (count * size + 15) & ~15;

    if (heap->next + length <= heap->base + heap->size) {
        result = heap->next;
        heap->next += length;
    }
    return result;
}
