#include "sequence/commands.h"
#include "sequence/playback.h"

void music_set_master_volume(u32 channels, s32 volume)
{
    if (channels & 1) {
        gEffectsMasterVolume = volume;
    }
    if (channels & 2) {
        gMusicMasterVolume = volume;
    }
}
