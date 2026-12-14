#include "audio_transition.h"
#include "heap.h"
#include "sequence/playback.h"

s32 poll_audio_transitions(void) {
    s32 i;
    s32 busy = 0;

    for (i = 0; i < 8; i++) {
        switch (gAudioTransitions[i].kind) {
            case AUDIO_STOP:
                if (gAudioTransitions[i].delay == -1) {
                    if (!music_count_handle(gAudioTransitions[i].handle)) {
                        gAudioTransitions[i].delay = 30;
                    }
                    busy = 1;
                } else {
                    gAudioTransitions[i].delay--;
                    if (gAudioTransitions[i].delay == 0) {
                        gAudioTransitions[i].data = NULL;
                        gAudioTransitions[i].handle = 0;
                        gAudioTransitions[i].kind = AUDIO_FREE;
                    } else {
                        busy = 1;
                    }
                }
                break;
            case AUDIO_RELEASE:
                if (gAudioTransitions[i].data != NULL) {
                    if (gAudioTransitions[i].delay == -1) {
                        if (!music_count_handle(gAudioTransitions[i].handle)) {
                            gAudioTransitions[i].delay = 30;
                        }
                        busy = 1;
                    } else {
                        gAudioTransitions[i].delay--;
                        if (gAudioTransitions[i].delay == 0) {
                            resource_deallocate(gAudioTransitions[i].data);
                            gAudioTransitions[i].data = NULL;
                            gAudioTransitions[i].handle = 0;
                            gAudioTransitions[i].kind = AUDIO_FREE;
                        } else {
                            busy = 1;
                        }
                    }
                }
                break;
        }
    }

    for (i = 0; !busy && i < 8; i++) {
        if (gAudioTransitions[i].data != NULL && gAudioTransitions[i].destination != NULL &&
            gAudioTransitions[i].kind == AUDIO_START) {
            *gAudioTransitions[i].destination = music_start_song(gAudioTransitions[i].data);
            gAudioTransitions[i].data = NULL;
            gAudioTransitions[i].destination = NULL;
            gAudioTransitions[i].handle = 0;
            gAudioTransitions[i].kind = AUDIO_FREE;
        }
    }
    return busy;
}
