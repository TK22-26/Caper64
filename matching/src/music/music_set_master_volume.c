#include "sequence/commands.h"

void music_set_master_volume(u32 channels, s32 volume)
{
    if (channels & 1) {
        D_800B067C = volume;
    }
    if (channels & 2) {
        D_800B067E = volume;
    }
}
