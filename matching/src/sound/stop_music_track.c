#include "common.h"
#include "audio_transition.h"

extern void *gSongData;
extern s32 gSongHandle;

void stop_music_track(void) {
    if (gSongData != NULL) {
        retire_music_buffer(gSongData, gSongHandle, 0);
        gSongData = NULL;
        gSongHandle = 0;
    }
}
