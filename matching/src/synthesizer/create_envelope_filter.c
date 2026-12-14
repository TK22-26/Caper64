#include "common.h"
#include "sdk/filters.h"

void create_envelope_filter(AudioEnvelope *env, AudioHeap *heap)
{
    initialize_signal_filter(&env->base, pull_legacy_envelope, configure_legacy_envelope, 4);
    env->state = allocate_audio_block(NULL, 0, heap, 1, 80);
    env->first = 1;
    env->motion = 0;
    env->volume = 1;
    env->leftTarget = 1;
    env->rightTarget = 1;
    env->left = 1;
    env->right = 1;
    env->dry = 0;
    env->wet = 0;
    env->leftStep = 1;
    env->leftFraction = 0;
    env->leftStep = 1;
    env->leftFraction = 0;
    env->elapsed = 0;
    env->duration = 0;
    env->pan = 0;
    env->head = NULL;
    env->tail = NULL;
    env->offset = 0;
}
