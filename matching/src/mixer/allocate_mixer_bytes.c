#include "sequence/mixer.h"
#include "sequence/commands.h"

void *allocate_mixer_bytes(s32 bytes)
{
    return allocate_audio_block(NULL, 0, &gMixerHeap, 1, bytes);
}
