#include "sequence/commands.h"
#include "sequence/worker.h"

void create_audio_queue(s32 capacity)
{
    if (capacity < 64) {
        capacity = 64;
    } else if (capacity > 1024) {
        capacity = 1024;
    }
    gVoiceCommands = allocate_mixer_bytes(capacity * sizeof(VoiceCommand));
    gVoiceCommandCapacity = capacity;
    gVoiceCommandWriteIndex = 0;
    gVoiceCommandReadIndex = 0;
}
