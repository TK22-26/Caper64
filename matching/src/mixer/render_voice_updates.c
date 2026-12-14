#include "common.h"
#include "sdk/mixer.h"

typedef struct {
    AudioUpdate *next;
    s32 time;
    s16 type;
    s16 unityPitch;
    f32 pitch;
    s16 volume;
    u8 pan;
    u8 effectMix;
    s32 attack;
    WaveTable *wave;
} VoiceStart;

extern s16 D_80090550[];
void return_mixer_update(AudioUpdate *update);
void retire_mixer_voice(AudioLink *voice);
s16 step_voice_gain(s32 gain, s32 samples, s16 whole, u16 fraction);

#define ROUND_BLOCK(n) ((((n) + MIXER_BLOCK / 2) / MIXER_BLOCK) * MIXER_BLOCK)

AudioCommand *render_voice_updates(PhysicalVoice *source, s32 offset, AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    PhysicalVoice *voice = source;
    s32 time = offset;
    s32 remaining = MIXER_BLOCK;
    s16 aux = 0;
    s16 out = 0;
    AudioUpdate *update;

    while (voice->envelope.head) {
        s32 previous = time;
        s32 count;

        time = voice->envelope.head->time;
        count = ROUND_BLOCK(time - previous);
        if (!count) {
            time = previous;
        }
        if (count > remaining) {
            break;
        }

        switch (voice->envelope.head->type) {
        case 13: {
            VoiceStart *start = (VoiceStart *)voice->envelope.head;

            if (start->unityPitch) {
                voice->resampler.unityPitch = 1;
            }
            configure_voice_decoder(voice, SET_WAVE, start->wave);
            voice->envelope.motion = 1;
            voice->envelope.first = 1;
            voice->envelope.elapsed = 0;
            voice->envelope.duration = ROUND_BLOCK(start->attack);
            voice->envelope.volume = (start->volume * start->volume) >> 15;
            voice->envelope.pan = start->pan;
            voice->envelope.dry = D_80090550[start->effectMix];
            voice->envelope.wet = D_80090550[127 - start->effectMix];
            if (start->attack) {
                voice->envelope.left = 1;
                voice->envelope.right = 1;
            } else {
                voice->envelope.left = (voice->envelope.volume * D_80090550[voice->envelope.pan]) >> 15;
                voice->envelope.right = (voice->envelope.volume * D_80090550[127 - voice->envelope.pan]) >> 15;
            }
            voice->resampler.ratio = start->pitch;
            break;
        }
        case SET_VOLUME:
        case SET_PAN:
        case SET_EFFECT_MIX:
            cursor = mix_voice_envelope(voice, &out, &aux, count, cursor);
            if (voice->envelope.elapsed >= voice->envelope.duration) {
                voice->envelope.leftTarget = (voice->envelope.volume * D_80090550[voice->envelope.pan]) >> 15;
                voice->envelope.rightTarget = (voice->envelope.volume * D_80090550[127 - voice->envelope.pan]) >> 15;
                voice->envelope.left = voice->envelope.leftTarget;
                voice->envelope.right = voice->envelope.rightTarget;
                voice->envelope.elapsed = voice->envelope.duration;
            } else {
                voice->envelope.left = step_voice_gain(voice->envelope.left, voice->envelope.elapsed,
                                                        voice->envelope.leftStep, voice->envelope.leftFraction);
                voice->envelope.right = step_voice_gain(voice->envelope.right, voice->envelope.elapsed,
                                                         voice->envelope.rightStep, voice->envelope.rightFraction);
            }
            if (!voice->envelope.left) {
                voice->envelope.left = 1;
            }
            if (!voice->envelope.right) {
                voice->envelope.right = 1;
            }
            if (voice->envelope.head->type == SET_PAN) {
                voice->envelope.pan = voice->envelope.head->value.number;
            }
            if (voice->envelope.head->type == SET_VOLUME) {
                voice->envelope.elapsed = 0;
                voice->envelope.volume = (voice->envelope.head->value.number *
                                          voice->envelope.head->value.number) >> 15;
                voice->envelope.duration = ROUND_BLOCK(voice->envelope.head->duration);
            }
            if (voice->envelope.head->type == SET_EFFECT_MIX) {
                voice->envelope.dry = D_80090550[voice->envelope.head->value.number];
                voice->envelope.wet = D_80090550[127 - voice->envelope.head->value.number];
            }
            voice->envelope.first = 1;
            break;
        case START_VOICE: {
            AudioUpdate *start = voice->envelope.head;

            if (start->unityPitch) {
                voice->resampler.unityPitch = 1;
            }
            configure_voice_decoder(voice, SET_WAVE, start->value.wave);
            voice->envelope.motion = 1;
            break;
        }
        case STOP_VOICE:
            cursor = mix_voice_envelope(voice, &out, &aux, count, cursor);
            control_physical_voice(voice, RESET_VOICE, NULL);
            break;
        case 0: {
            AudioUpdate *release = voice->envelope.head;

            ((PhysicalVoice *)release->value.wave)->offset = 0;
            retire_mixer_voice(release->value.wave);
            break;
        }
        case SET_PITCH:
            cursor = mix_voice_envelope(voice, &out, &aux, count, cursor);
            voice->resampler.ratio = voice->envelope.head->value.ratio;
            break;
        case 8:
            cursor = mix_voice_envelope(voice, &out, &aux, count, cursor);
            voice->resampler.unityPitch = 1;
            break;
        case SET_WAVE:
            cursor = mix_voice_envelope(voice, &out, &aux, count, cursor);
            configure_voice_decoder(voice, SET_WAVE, voice->envelope.head->value.wave);
            break;
        default:
            cursor = mix_voice_envelope(voice, &out, &aux, count, cursor);
            control_physical_voice(voice, voice->envelope.head->type, voice->envelope.head->value.wave);
            break;
        }

        remaining -= count;
        aux += count * 2;
        update = voice->envelope.head;
        voice->envelope.head = update->next;
        if (voice->envelope.head == NULL) {
            voice->envelope.tail = NULL;
        }
        return_mixer_update(update);
    }
    cursor = mix_voice_envelope(voice, &out, &aux, remaining, cursor);
    if (voice->envelope.elapsed > voice->envelope.duration) {
        voice->envelope.elapsed = voice->envelope.duration;
    }
    return cursor;
}
