#include "common.h"

typedef struct {
    u32 start, end;
} SongEntry;

extern SongEntry D_80086630[];
extern void *D_800BFB80;
extern s32 D_800B3280;
extern void retire_music_buffer(void *data, s32 handle, s32 delay);
extern void *load_rom_block(u32 start, u32 size);
extern s32 music_start_song(void *data);

void load_music_track(s32 track) {
    if (D_800BFB80 != NULL) {
        retire_music_buffer(D_800BFB80, D_800B3280, 0);
        D_800BFB80 = NULL;
        D_800B3280 = 0;
    }

    D_800BFB80 = load_rom_block(D_80086630[track].start, D_80086630[track].end - D_80086630[track].start);
    if (D_800BFB80 != NULL) {
        D_800B3280 = music_start_song(D_800BFB80);
    }
}
