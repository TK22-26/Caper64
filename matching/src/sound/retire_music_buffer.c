#include "audio_transition.h"
#include "sequence/playback.h"

void retire_music_buffer(void *data, s32 handle, s32 fade) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (gAudioTransitions[i].data == data && gAudioTransitions[i].kind == AUDIO_START) {
            gAudioTransitions[i].data = NULL;
            gAudioTransitions[i].destination = NULL;
            gAudioTransitions[i].handle = 0;
            gAudioTransitions[i].kind = AUDIO_FREE;
        }
    }

    music_stop_handle(handle, fade);
    gAudioTransitions[gAudioTransitionWriteIndex].data = data;
    gAudioTransitions[gAudioTransitionWriteIndex].handle = handle;
    gAudioTransitions[gAudioTransitionWriteIndex].delay = -1;
    gAudioTransitions[gAudioTransitionWriteIndex].kind = AUDIO_RELEASE;
    if (++gAudioTransitionWriteIndex >= 8) {
        gAudioTransitionWriteIndex = 0;
    }
}
