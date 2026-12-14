#include "sequence/track.h"

u8 *track_loop_end(MusicTrack *track, u8 *pc)
{
    s32 depth = track->loopDepth - 1;

    if (track->repeat[depth] != 0xFF && --track->repeat[depth] == 0) {
        track->loopDepth = depth;
        depth = -1;
    }

    if (depth >= 0) {
        pc = track->loopPC[depth];
        track->levelPC = track->loopLevelPC[depth];
        track->pitchPC = track->loopPitchPC[depth];
        track->level = track->loopLevel[depth];
        track->basePitch = track->loopPitch[depth];
        track->levelStep = track->loopLevelStep[depth];
        track->pitchStep = track->loopPitchStep[depth];
        track->pitch = track->basePitch * track->pitchScale;
    }
    return pc;
}
