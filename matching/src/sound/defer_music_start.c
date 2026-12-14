#include "audio_transition.h"

void defer_music_start(void *data, s32 *destination) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (gAudioTransitions[i].data != NULL && gAudioTransitions[i].destination != NULL &&
            gAudioTransitions[i].kind == AUDIO_START) {
            gAudioTransitions[i].data = NULL;
            gAudioTransitions[i].destination = NULL;
            gAudioTransitions[i].handle = 0;
            gAudioTransitions[i].kind = AUDIO_FREE;
        }
    }

    gAudioTransitions[gAudioTransitionWriteIndex].data = data;
    gAudioTransitions[gAudioTransitionWriteIndex].destination = destination;
    gAudioTransitions[gAudioTransitionWriteIndex].kind = AUDIO_START;
    if (++gAudioTransitionWriteIndex >= 8) {
        gAudioTransitionWriteIndex = 0;
    }
}
