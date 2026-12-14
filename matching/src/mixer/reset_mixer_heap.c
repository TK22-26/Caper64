#include "sequence/mixer.h"
#include "sequence/commands.h"

void reset_mixer_heap(u8 *buffer, s32 bytes)
{
    fill_mixer_bytes(buffer, 0, bytes);
    initialize_audio_heap(&gMixerHeap, buffer, bytes);
}
