#include "common.h"
#include "sequence/envelope.h"

typedef struct {
    u16 instrument;
    u16 envelope;
    u8 pan, pitch;
} DrumNote;

static __inline__ void read_note_duration(MusicTrack *track)
{
    u8 duration = *track->pc++;
    if (duration < 128) {
        track->duration = duration;
    } else {
        track->duration = *track->pc++ + ((duration & 0x7F) << 8);
    }
}

void music_read_note(MusicTrack *track, s32 index)
{
    u8 *pc = track->pc;
    s32 note;
    u8 value;

    if (pc) {
    nextCommand:
        value = *pc;
        if (value >= 128) {
            pc = gTrackCommandHandlers[value & 0x7F](track, pc + 1);
            if (pc) {
                goto nextCommand;
            }
        }
    }
    track->pc = pc;
    if (pc) {
        track->previousFrequency = track->heldFrequency;
        note = *track->pc++;
        if (track->override) {
            u8 velocity = *track->pc++;

            if (velocity >= 0x80) {
                velocity &= 0x7F;
                track->override = 0;
                track->overrideValue = velocity;
            }
            if (note != 0x60) {
                track->velocity = velocity;
            }
        } else {
            track->velocity = track->overrideValue;
        }

        if (track->noteLength) {
            if (track->notePending) {
                track->notePending = 0;
                read_note_duration(track);
            } else {
                track->duration = track->noteLength;
            }
        } else {
            read_note_duration(track);
        }
        track->panSource = track->noteEnd;
        track->elapsed = 0;
        track->pitchOffset = 0;
        track->noteEnd += track->duration << 8;
        track->sweepTicks = track->sweepStep;

        if (track->song && !track->curve && track->song->detail[track->instrument] == 0xFFFF) {
            note = 0x60;
        }
        if (note != 0x60) {
            SoundBank *bank = track->source;
            u16 sample;
            u8 mix;
            f32 frequency;

            if (track->curve) {
                track->instrument = ((DrumNote *)track->curve)[note].instrument;
                track->pan = ((DrumNote *)track->curve)[note].pan >> 1;
                read_track_envelope(track, track->song->envelopes +
                                    ((DrumNote *)track->curve)[note].envelope * 7);
                note = ((DrumNote *)track->curve)[note].pitch;
            }
            if (!track->flagD6) {
                begin_envelope(track);
            }
            if (track->panStep) {
                reset_pan_sweep(track);
            }
            sample = track->instrument;
            if (track->song) {
                sample = track->song->detail[sample];
            } else {
                sample = track->effects->detail[sample];
            }

            if (!track->flagD7) {
                track->pending = bank->waves[sample];
                if (track->active && track->lastVolume) {
                    track->lastVolume = 0;
                    set_voice_volume(&gSequenceVoices[index], 0, gMusicTickMicroseconds);
                } else {
                    key_on_track(track, index);
                }
            }
            frequency = note + bank->tuning[sample];
            track->frequency = frequency;
            /* Apply the signed pitch offset unless the track has deferred it. */
            value = track->note * (1 - track->paramPending);
            if (value & 0x80) {
                track->frequency = frequency + (f32)(value - 256);
            } else {
                track->frequency = frequency + (f32)value;
            }
            mix = track->paramCA;
            if (mix != track->lastEffectMix) {
                track->lastEffectMix = mix;
                set_voice_effect_mix(&gSequenceVoices[index], track->effectMix +
                                     (((128 - track->effectMix) * mix) >> 7));
            }
        } else if (track->envelopeStage < 4) {
            track->envelopeStage = 4;
            track->attackLevel = 1;
            track->envelopeTime = track->clock;
            track->releaseStart = track->decayLevel;
        }
    } else if (track->active) {
        track->active = 0;
        set_voice_volume(&gSequenceVoices[index], 0, gMusicTickMicroseconds);
        stop_mixer_voice(&gSequenceVoices[index]);
    }
}
