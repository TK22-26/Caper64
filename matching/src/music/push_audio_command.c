#include "sequence/commands.h"

s32 push_audio_command(VoiceCommand *command)
{
    s32 next = (D_800B06A8 + 1) % D_800B06AC;

    if (next == D_800B06A4) {
        return 0;
    }
    move_mixer_bytes((u8 *)&D_800B06B0[D_800B06A8], (u8 *)command, sizeof(VoiceCommand));
    D_800B06A8 = next;
    return 1;
}
