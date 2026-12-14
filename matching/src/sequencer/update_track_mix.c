#include "sequence/track.h"

#include "sequence/commands.h"

void update_track_mix(MusicTrack *track, s32 index)
{
    u32 volume;

    volume = (u32)(track->level * track->decayLevel * track->velocity * track->volume) >> 13;
    if (volume > 0x7FFF) {
        volume = 0x7FFF;
    }
    if (!track->effects) {
        volume *= D_800B067E;
    } else {
        volume *= D_800B067C;
    }
    volume >>= 15;
    if (track->fade != -1) {
        volume = volume * track->fade / track->fadeLength;
    }
    if (volume != track->lastVolume) {
        track->lastVolume = volume;
        set_voice_volume(&D_800B0668[index], volume, D_800B0678);
    }
    volume = ((track->pan * track->balance) >> 7) & 0x7F;
    if (volume != track->lastPan) {
        track->lastPan = volume;
        set_voice_pan(&D_800B0668[index], volume);
    }
}
