#include "common.h"
#include "sdk/envelope.h"

AudioCommand *pull_legacy_envelope(AudioFilter *filter, s16 *offset, s32 count, s32 time,
                                   AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    AudioEnvelope *env = (AudioEnvelope *)filter;
    s16 output = 0;
    s16 input = 0;
    s32 now = time;
    s32 samples;
    AudioUpdate *update;
    AudioUpdate *finished;

    while (env->head) {
        s32 last = now;
        now = env->head->time;
        samples = now - last;
        if (samples > count) {
            break;
        }

        switch (env->head->type) {
        case 13: {
            AudioFilter *base = &env->base;
            StartUpdate *start = (StartUpdate *)env->head;

            if (start->unityPitch) {
                env->base.set(&env->base, 8, NULL);
            }
            env->base.set(&env->base, SET_WAVE, start->wave);
            env->base.set(&env->base, PLAY_VOICE, NULL);
            env->first = 1;
            env->elapsed = 0;
            env->duration = start->duration;
            env->volume = (start->volume * start->volume) >> 15;
            env->pan = start->pan;
            env->dry = gLegacyPanGain[start->mix];
            env->wet = gLegacyPanGain[127 - start->mix];
            if (start->duration) {
                env->left = 1;
                env->right = 1;
            } else {
                env->left = (env->volume * gLegacyPanGain[env->pan]) >> 15;
                env->right = (env->volume * gLegacyPanGain[127 - env->pan]) >> 15;
            }
            if (base->source != NULL) {
                base->source->set(base->source, SET_PITCH, start->pitch);
            }
            break;
        }
        case SET_VOLUME:
        case SET_PAN:
        case SET_EFFECT_MIX:
            cursor = mix_legacy_envelope(env, &input, &output, samples, time, cursor);
            if (env->elapsed >= env->duration) {
                env->leftTarget = (env->volume * gLegacyPanGain[env->pan]) >> 15;
                env->rightTarget = (env->volume * gLegacyPanGain[127 - env->pan]) >> 15;
                env->elapsed = env->duration;
                env->left = env->leftTarget;
                env->right = env->rightTarget;
            } else {
                env->left = (s32)apply_envelope_rate(env->left, env->elapsed, env->leftStep,
                                                     env->leftFraction);
                env->right = (s32)apply_envelope_rate(env->right, env->elapsed, env->rightStep,
                                                      env->rightFraction);
            }
            if (!env->left) {
                env->left = 1;
            }
            if (!env->right) {
                env->right = 1;
            }
            if (env->head->type == SET_PAN) {
                env->pan = env->head->value.number;
            }
            if (env->head->type == SET_VOLUME) {
                env->elapsed = 0;
                env->volume = (env->head->value.number * env->head->value.number) >> 15;
                env->duration = env->head->duration;
            }
            if (env->head->type == SET_EFFECT_MIX) {
                env->dry = gLegacyPanGain[env->head->value.number];
                env->wet = gLegacyPanGain[127 - env->head->value.number];
            }
            env->first = 1;
            break;
        case START_VOICE:
            update = env->head;
            if (update->unityPitch) {
                env->base.set(&env->base, 8, NULL);
            }
            env->base.set(&env->base, SET_WAVE, update->value.wave);
            env->base.set(&env->base, PLAY_VOICE, NULL);
            break;
        case STOP_VOICE:
            cursor = mix_legacy_envelope(env, &input, &output, samples, time, cursor);
            env->base.set(&env->base, RESET_VOICE, NULL);
            break;
        case 0: { /* Release the physical voice. */
            AudioUpdate *release = env->head;
            AudioSynth *synth = gAudioSynth;

            ((AudioVoice *)release->value.wave)->offset = 0;
            retire_voice(synth, release->value.wave);
            break;
        }
        default:
            cursor = mix_legacy_envelope(env, &input, &output, samples, time, cursor);
            env->base.set(&env->base, env->head->type, env->head->value.wave);
            break;
        }

        count -= samples;
        output += samples * 2;
        finished = env->head;
        env->head = finished->next;
        if (!env->head) {
            env->tail = NULL;
        }
        release_audio_update(finished);
    }
    cursor = mix_legacy_envelope(env, &input, &output, count, time, cursor);
    if (env->elapsed > env->duration) {
        env->elapsed = env->duration;
    }
    return cursor;
}
