#include "common.h"
#include "sequence/track.h"
#include "sequence/commands.h"

void process_audio_command(VoiceCommand *command);

s32 music_tick(AudioPlayer *player)
{
    MusicTrack *track;
    s32 i;
    u8 mix;
    f32 pitch;

    while (D_800B06A4 != D_800B06A8) {
        process_audio_command(&D_800B06B0[D_800B06A4]);
        if (++D_800B06A4 == D_800B06AC) {
            D_800B06A4 = 0;
        }
    }

    i = -4;
    track = D_800B066C;
    for (; i < D_800B0664 - 4; i++, track++) {
        if (!track->pc || (track->status & 1)) {
            continue;
        }
        if (track->pending) {
            key_on_track(track, i);
        }
        track->clock += track->tempo;
        if (track->duration != 0x7FFF) {
            while ((s32)(track->noteEnd - track->clock) < 0 && track->pc) {
                music_read_note(track, i);
            }
            if (!track->pc) {
                continue;
            }
        }
        if (track->levelPC && track->levelClock - track->clock < 0) {
            tick_level_curve(track);
        }
        if (track->pitchPC && track->pitchClock - track->clock < 0) {
            tick_pitch_curve(track);
        }
        if (track->fade != -1 && --track->fade == -1) {
            track->levelPC = NULL;
            track->pitchPC = NULL;
            track->song = NULL;
            track->effects = NULL;
            track->handle = 0;
            track->pending = NULL;
            track->pc = NULL;
            if (track->active) {
                track->active = 0;
                stop_mixer_voice(&D_800B0668[i]);
            }
        }
        if (track->active) {
            if (track->envelopeStage) {
                tick_envelope(track);
            }
            if (track->panStep && (s32)(track->panOrigin - track->clock) < 0) {
                tick_pan_sweep(track);
            }
            pitch = track->tuning;
            if (track->vibratoPeriod) {
                pitch += track_vibrato(track);
            }
            if (track->sweep) {
                pitch += tick_pitch_switch(track);
            }
            if (!track->pending) {
                update_track_pitch(track, i, pitch);
                update_track_mix(track, i);
                mix = track->paramCA;
                if (mix != track->lastEffectMix) {
                    track->lastEffectMix = mix;
                    set_voice_effect_mix(&D_800B0668[i], track->effectMix +
                                         (((128 - track->effectMix) * mix) >> 7));
                }
            }
        }
        track->elapsed = (track->clock - track->panSource) >> 8;
    }
    return D_800B0678;
}
