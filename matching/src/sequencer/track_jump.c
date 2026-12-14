#include "sequence/track.h"

u8 *track_jump(MusicTrack *track, u8 *pc)
{
    s32 jump;
    u32 offset;

    jump = (s32)*pc++ << 8;
    jump = jump + *pc++;
    offset = (s32)*pc++ << 8;
    offset = offset + *pc++;
    track->levelStep = 1;
    track->levelPC = track->levelStart + offset;
    offset = (s32)*pc++ << 8;
    offset = offset + *pc++;
    track->pitchStep = 1;
    track->pitchPC = track->pitchStart + offset;
    return track->start + jump;
}
