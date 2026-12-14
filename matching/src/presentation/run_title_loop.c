#include "common.h"
#include "screen_graphics.h"

typedef struct {
    char room[16];
    char entrance[16];
    char recording[16];
    s32 episode;
} AttractDemo;

extern u8 D_00A8DE40[], D_00D0D3F0[], catalog_end[];
extern char *D_80084650[];
extern s32 D_80084660[];
extern AttractDemo D_80084674[5];
extern u32 D_80086640, D_80086644;
extern s32 D_80086EDC, D_80086EE0, D_800B327C, D_800B3280;
extern s32 D_800BAFF4, D_800BB004, D_800BB0B4, D_800BB0C0;
extern s32 D_800BB4C8, D_800BB4E8, D_800BB9D0, D_800C0230, D_800C0DD0;
extern char D_800BB028[], D_800C0DD8[], *D_800BFB20;
extern void *D_800BFB80, *D_800C0D88, *D_800C15CC;

extern s32 initialize_game_memory(void);
extern s32 initialize_audio_runtime(void);
extern s32 allocate_graphics_buffers(void);
extern void reset_game_globals(void);
extern s32 resource_open_catalog(void *catalog, u32 offset, u32 size, u32 data);
extern s32 allocate_script_buffers(void);
extern s32 load_audio_banks(void);
extern s32 load_inventory_art(void);
extern void *load_rom_block(u32 start, u32 size);
extern void check_tv_standard(void);
extern void startup_pak_check(void);
extern void vi_set_features(u32 features);
extern void music_set_master_volume(s32 group, s32 volume);
extern s32 music_start_song(void *song);
extern s32 open_title_menu(void);
extern void defer_voice_stop(s32 handle, s32 fade);
extern void run_episode_loop(void);
extern void show_credits(s32 mode);
extern char *copy_string(char *destination, const char *source);

static inline void roll_credits(void) {
    D_800BB004 = 0;
    show_credits(0);
    D_800C0DD0 = D_800B3280;
}

static inline void play_episode(s32 newGame) {
    D_800BB004 = 0;
    if (newGame) {
        D_800B327C = 0;
    }
    defer_voice_stop(D_800C0DD0, 0);
    D_800BFB80 = NULL;
    D_800B3280 = 0;
    D_800C0DD0 = 0;
    run_episode_loop();
    D_800BFB80 = D_800C15CC;
    D_800B3280 = music_start_song(D_800BFB80);
    D_800C0DD0 = D_800B3280;
    if (D_800BB004) {
        roll_credits();
    }
}

void run_title_loop(void *arg) {
    s32 demo = 0;

    D_800BB4E8 = D_800C0230;
    if (!initialize_game_memory() || !initialize_audio_runtime() || !allocate_graphics_buffers()) {
        return;
    }
    reset_game_globals();
    if (!resource_open_catalog(D_800C0D88, (u32)D_00A8DE40,
                               (u32)catalog_end - (u32)D_00A8DE40, (u32)D_00D0D3F0) ||
        !allocate_script_buffers() || !load_audio_banks() || !load_inventory_art()) {
        return;
    }
    D_800C15CC = load_rom_block(D_80086640, D_80086644 - D_80086640);
    if (D_800C15CC == NULL) {
        return;
    }
    D_800BFB80 = D_800C15CC;
    check_tv_standard();
    startup_pak_check();
    vi_set_features(2);
    vi_set_features(8);
    vi_set_features(16);
    vi_set_features(64);
    D_80086EE0 = 30;
    D_80086EDC = 85;
    music_set_master_volume(2, D_80086EE0 * 327);
    music_set_master_volume(1, D_80086EDC * 327);
    show_title_cards(D_80084650, 4, 30, 120, 25, D_80084660);
    D_800B3280 = music_start_song(D_800C15CC);
    D_800C0DD0 = D_800B3280;

    for (;;) {
        D_800BB0C0 = 0;
        D_800BAFF4 = 0;
        D_800BB9D0 = 0;
        D_800B327C = 0;
        D_800BB0B4 = 0;
        D_800BB004 = 0;
        if (!open_title_menu()) {
            if (D_800B327C) {
                play_episode(1);
            } else if (D_800BB004) {
                roll_credits();
            } else if (D_800BB0B4) {
                play_episode(0);
            }
        } else {
            D_800BFB80 = NULL;
            D_800B3280 = 0;
            copy_string(D_800C0DD8, D_80084674[demo].room);
            copy_string(D_800BB028, D_80084674[demo].entrance);
            D_800BFB20 = D_80084674[demo].recording;
            D_800BB4C8 = 1;
            D_800BB9D0 = D_80084674[demo].episode;
            ++demo;
            run_episode_loop();
            if (demo >= 5) {
                demo = 0;
            }
            D_800B3280 = D_800C0DD0;
            D_800BFB80 = D_800C15CC;
        }
    }
}
