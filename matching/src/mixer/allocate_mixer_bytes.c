#include "sequence/mixer.h"

void *allocate_mixer_bytes(s32 bytes)
{
    return allocate_audio_block(NULL, 0, &D_800B08D0, 1, bytes);
}
