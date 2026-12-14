#include "sequence/commands.h"

void create_audio_queue(s32 capacity)
{
    if (capacity < 64) {
        capacity = 64;
    } else if (capacity > 1024) {
        capacity = 1024;
    }
    D_800B06B0 = allocate_mixer_bytes(capacity * sizeof(VoiceCommand));
    D_800B06AC = capacity;
    D_800B06A8 = 0;
    D_800B06A4 = 0;
}
