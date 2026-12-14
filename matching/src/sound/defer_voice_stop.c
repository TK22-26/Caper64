#include "audio_transition.h"

void defer_voice_stop(s32 handle, s32 fade) {
    music_stop_handle(handle, fade);
    D_80094740[D_800947E0].data = NULL;
    D_80094740[D_800947E0].handle = handle;
    D_80094740[D_800947E0].delay = -1;
    D_80094740[D_800947E0].kind = AUDIO_STOP;
    if (++D_800947E0 >= 8) {
        D_800947E0 = 0;
    }
}
