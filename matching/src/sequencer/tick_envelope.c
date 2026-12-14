#include "sequence/track.h"

void tick_envelope(MusicTrack *track)
{
    s32 t;

    if ((s32)(track->envelopeTime - track->clock) < 0 && track->envelopeStage < 4) {
        track->envelopeStage = 4;
        track->attackLevel = 1;
        track->releaseStart = track->decayLevel;
    }
    track->attackLevel = track->attack;
    switch (track->envelopeStage) {
        case 1:
            t = (((track->clock - track->panSource) >> 8) * track->attackRate) >> 10;
            if (t < track->decayTime) {
                track->decayLevel = track->decay + (s32)(track->decayRate * t);
            } else {
                track->envelopeStage++;
                track->decayLevel = track->sustain;
            }
            break;
        case 2:
            t = ((((track->clock - track->panSource) >> 8) - track->decayTime) * track->attackRate) >> 10;
            if (t < track->sustainTime) {
                track->decayLevel = track->sustain + (s32)(track->sustainRate * t);
            } else {
                track->envelopeStage++;
                track->decayLevel = track->release;
            }
            break;
        case 3:
            break;
        case 4:
            t = (((track->clock - track->envelopeTime) >> 8) * track->attackRate) >> 10;
            if (t < track->releaseTime) {
                track->decayLevel = track->releaseStart - (s32)(track->releaseRate * t * track->releaseStart);
            } else {
                track->envelopeStage++;
                track->decayLevel = 0;
            }
            break;
    }
}
