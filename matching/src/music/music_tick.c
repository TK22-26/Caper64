#include "common.h"
#include "sequence/track.h"
#include "sequence/commands.h"

s32 music_tick(AudioPlayer *player)
{
    MusicTrack *track;
    s32 i;
    u8 mix;
    f32 pitch;

    while (gVoiceCommandReadIndex != gVoiceCommandWriteIndex) {
        process_audio_command(&gVoiceCommands[gVoiceCommandReadIndex]);
        if (++gVoiceCommandReadIndex == gVoiceCommandCapacity) {
            gVoiceCommandReadIndex = 0;
        }
    }

    i = -4;
    track = gMusicTracks;
    for (; i < gTrackCapacity - 4; i++, track++) {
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
                stop_mixer_voice(&gSequenceVoices[i]);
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
                    set_voice_effect_mix(&gSequenceVoices[i], track->effectMix +
                                         (((128 - track->effectMix) * mix) >> 7));
                }
            }
        }
        track->elapsed = (track->clock - track->panSource) >> 8;
    }
    return gMusicTickMicroseconds;
}
