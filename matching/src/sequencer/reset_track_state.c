#include "common.h"
#include "sequence/track.h"

void reset_track_state(MusicTrack *track)
{
    u8 *bytes = (u8 *)track;
    u8 active = track->active;
    u32 i;

    /* A voice can still be playing when its sequence slot is reused. */
    track->pc = NULL;
    for (i = 0; i < sizeof(MusicTrack); i++) {
        *bytes++ = 0;
    }

    track->lastEffectMix = 0xFF;
    track->lastPan = 0xFF;
    track->tempo = track->baseTempo = 0x6000 / gMusicTicksPerSecond;
    track->overrideValue = 127;
    track->level = 127;
    track->sustain = 127;
    track->pan = 64;

    track->attack = 1;
    track->decayTime = 1;
    track->sustainTime = 255;
    track->release = 127;
    track->releaseTime = 15;

    track->lastVolume = 0xFFFF;
    track->duration = 1;
    track->levelStep = 1;
    track->pitchStep = 1;
    track->fade = -1;
    track->volume = 128;
    track->balance = 128;
    track->tempoScale = 128;
    track->previousPitch = 99.9f;
    track->pitchScale = 1.0f / 32.0f;
    track->decayRate = 1.0f;
    track->sustainRate = 1.0f / 255.0f;
    track->releaseRate = 1.0f / 15.0f;
    track->source = gPrimarySoundBank ? gPrimarySoundBank : gSecondarySoundBank;
    track->active = active;
}
