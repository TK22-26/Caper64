#include "audio_transition.h"
#include "sequence/playback.h"

void defer_voice_stop(s32 handle, s32 fade) {
    music_stop_handle(handle, fade);
    gAudioTransitions[gAudioTransitionWriteIndex].data = NULL;
    gAudioTransitions[gAudioTransitionWriteIndex].handle = handle;
    gAudioTransitions[gAudioTransitionWriteIndex].delay = -1;
    gAudioTransitions[gAudioTransitionWriteIndex].kind = AUDIO_STOP;
    if (++gAudioTransitionWriteIndex >= 8) {
        gAudioTransitionWriteIndex = 0;
    }
}
