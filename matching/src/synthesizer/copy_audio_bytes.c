#include "common.h"

void copy_audio_bytes(const u8 *src, u8 *dst, s32 size)
{
    s32 i;

    for (i = 0; i < size; i++) {
        *dst++ = *src++;
    }
}
