#include "common.h"
#include "sdk/audio.h"

void initialize_audio_heap(AudioHeap *heap, u8 *base, s32 size)
{
    s32 padding = 16 - ((u32)base & 15);

    if (padding != 16) {
        heap->base = base + padding;
    } else {
        heap->base = base;
    }
    heap->size = size;
    heap->count = 0;
    heap->next = heap->base;
}
