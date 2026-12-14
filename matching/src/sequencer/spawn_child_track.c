#include "sequence/track.h"

u8 *spawn_child_track(MusicTrack *track, u8 *pc)
{
    s32 effect = *pc++;
    s32 handle;
    s32 i;
    MusicTrack *child;

    if (effect >= 128) {
        effect = ((effect & 0x7F) << 8) + *pc++;
    }
    track->priority += 1;
    handle = request_effect_track(track->effects, effect, track->volume, track->balance, track->priority);
    track->priority--;
    if (handle) {
        for (i = 0, child = gMusicTracks; i < gTrackCapacity; i++, child++) {
            if (child->handle == handle) {
                child->handle = track->handle;
                child->source = track->source;
            }
        }
    }
    return pc;
}
