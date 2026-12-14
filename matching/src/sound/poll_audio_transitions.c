#include "audio_transition.h"

extern void resource_deallocate(void *buffer);
extern s32 music_count_handle(s32 handle);
extern s32 music_start_song(void *buffer);

s32 poll_audio_transitions(void) {
    s32 i;
    s32 busy = 0;

    for (i = 0; i < 8; i++) {
        switch (D_80094740[i].kind) {
            case AUDIO_STOP:
                if (D_80094740[i].delay == -1) {
                    if (!music_count_handle(D_80094740[i].handle)) {
                        D_80094740[i].delay = 30;
                    }
                    busy = 1;
                } else {
                    D_80094740[i].delay--;
                    if (D_80094740[i].delay == 0) {
                        D_80094740[i].data = NULL;
                        D_80094740[i].handle = 0;
                        D_80094740[i].kind = AUDIO_FREE;
                    } else {
                        busy = 1;
                    }
                }
                break;
            case AUDIO_RELEASE:
                if (D_80094740[i].data != NULL) {
                    if (D_80094740[i].delay == -1) {
                        if (!music_count_handle(D_80094740[i].handle)) {
                            D_80094740[i].delay = 30;
                        }
                        busy = 1;
                    } else {
                        D_80094740[i].delay--;
                        if (D_80094740[i].delay == 0) {
                            resource_deallocate(D_80094740[i].data);
                            D_80094740[i].data = NULL;
                            D_80094740[i].handle = 0;
                            D_80094740[i].kind = AUDIO_FREE;
                        } else {
                            busy = 1;
                        }
                    }
                }
                break;
        }
    }

    for (i = 0; !busy && i < 8; i++) {
        if (D_80094740[i].data != NULL && D_80094740[i].destination != NULL &&
            D_80094740[i].kind == AUDIO_START) {
            *D_80094740[i].destination = music_start_song(D_80094740[i].data);
            D_80094740[i].data = NULL;
            D_80094740[i].destination = NULL;
            D_80094740[i].handle = 0;
            D_80094740[i].kind = AUDIO_FREE;
        }
    }
    return busy;
}
