#include "audio_transition.h"

void defer_music_start(void *data, s32 *destination) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (D_80094740[i].data != NULL && D_80094740[i].destination != NULL &&
            D_80094740[i].kind == AUDIO_START) {
            D_80094740[i].data = NULL;
            D_80094740[i].destination = NULL;
            D_80094740[i].handle = 0;
            D_80094740[i].kind = AUDIO_FREE;
        }
    }

    D_80094740[D_800947E0].data = data;
    D_80094740[D_800947E0].destination = destination;
    D_80094740[D_800947E0].kind = AUDIO_START;
    if (++D_800947E0 >= 8) {
        D_800947E0 = 0;
    }
}
