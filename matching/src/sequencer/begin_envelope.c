#include "sequence/track.h"

void begin_envelope(MusicTrack *track)
{
    if (track->duration != 0x7FFF) {
        if (track->largeOffset) {
            track->envelopeTime = track->panSource + (track->largeOffset << 8);
        } else {
            track->envelopeTime = track->noteEnd - (track->smallOffset << 8);
        }
    } else {
        track->envelopeTime = track->panSource + 0x7FFFFFFF;
    }
    track->envelopeStage = 1;
    track->decayLevel = track->decay;
    track->attackLevel = track->attack;
}
