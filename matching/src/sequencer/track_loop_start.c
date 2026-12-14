#include "sequence/track.h"

u8 *track_loop_start(MusicTrack *track, u8 *pc)
{
    s32 depth = track->loopDepth;

    track->repeat[depth] = *pc++;
    track->loopPC[depth] = pc;
    track->loopLevelPC[depth] = track->levelPC;
    track->loopPitchPC[depth] = track->pitchPC;
    track->loopLevel[depth] = track->level;
    track->loopPitch[depth] = track->basePitch;
    track->loopLevelStep[depth] = track->levelStep;
    track->loopPitchStep[depth] = track->pitchStep;
    track->loopDepth++;
    return pc;
}
