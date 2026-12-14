#include "common.h"
#include "audio_transition.h"
#include "resources.h"
#include "sequence/playback.h"

typedef struct {
    u32 start, end;
} SongEntry;

extern SongEntry gSongTable[];
extern void *gSongData;
extern s32 gSongHandle;

void load_music_track(s32 track) {
    if (gSongData != NULL) {
        retire_music_buffer(gSongData, gSongHandle, 0);
        gSongData = NULL;
        gSongHandle = 0;
    }

    gSongData = load_rom_block(gSongTable[track].start, gSongTable[track].end - gSongTable[track].start);
    if (gSongData != NULL) {
        gSongHandle = music_start_song(gSongData);
    }
}
