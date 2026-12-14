#include "audio_transition.h"

void retire_music_buffer(void *data, s32 handle, s32 fade) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (D_80094740[i].data == data && D_80094740[i].kind == AUDIO_START) {
            D_80094740[i].data = NULL;
            D_80094740[i].destination = NULL;
            D_80094740[i].handle = 0;
            D_80094740[i].kind = AUDIO_FREE;
        }
    }

    music_stop_handle(handle, fade);
    D_80094740[D_800947E0].data = data;
    D_80094740[D_800947E0].handle = handle;
    D_80094740[D_800947E0].delay = -1;
    D_80094740[D_800947E0].kind = AUDIO_RELEASE;
    if (++D_800947E0 >= 8) {
        D_800947E0 = 0;
    }
}
