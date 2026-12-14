#include "common.h"

extern void retire_music_buffer(void *data, s32 handle, s32 delay);
extern void *D_800BFB80;
extern s32 D_800B3280;

void stop_music_track(void) {
    if (D_800BFB80 != NULL) {
        retire_music_buffer(D_800BFB80, D_800B3280, 0);
        D_800BFB80 = NULL;
        D_800B3280 = 0;
    }
}
