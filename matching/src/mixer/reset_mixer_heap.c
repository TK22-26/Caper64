#include "sequence/mixer.h"

void reset_mixer_heap(u8 *buffer, s32 bytes)
{
    fill_mixer_bytes(buffer, 0, bytes);
    initialize_audio_heap(&D_800B08D0, buffer, bytes);
}
