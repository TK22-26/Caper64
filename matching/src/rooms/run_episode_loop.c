#include "game_dialogue.h"
#include "screen_graphics.h"

extern u32 D_80086C28;
extern u8 D_800BB2B0;
extern u8 D_800B5954, D_800C0958, D_800C08C0, D_800C06B0;
extern char *D_80086C18[], *D_80086BB8[];
extern RoomBlock D_80086B78[], D_80086B58[], D_80086B98[];
extern RoomTextDirectory *D_800BBADC, *D_800C06BC;
extern RoomScript *D_80094864;

extern void begin_episode_clock(void);
extern void load_music_track(s32 track);
extern void stop_music_track(void);
extern s32 poll_audio_transitions(void);
extern u64 read_system_time(void);
extern void clear_script_buffers(void);
extern s32 initialize_inventory(void);
extern void clear_inventory(void);

#define CLOCK_MICROSECONDS() ((read_system_time() * 64) / 3000)

static inline void stop_episode_music(void) {
    u32 nextCheck;

    stop_music_track();
    while (poll_audio_transitions()) {
        nextCheck = CLOCK_MICROSECONDS() + 30000;
        while (CLOCK_MICROSECONDS() < nextCheck) {}
    }
}

void run_episode_loop(void) {
    s32 i;

    D_800BB0E8 = 0;
    resource_flush_catalog(D_800C0D88);
    begin_episode_clock();
    while (!D_800BB0E8) {
        D_800C0BA0 = 128;
        D_800BAFFC = 129;
        D_80086C28 = 0;
        D_800B3398 = 0;
        D_800BAFBC = 0;
        D_800BB0B0 = 0;
        D_800BBA6C = 224;
        D_800C0E18 = 0;
        D_800B31B0 = 0;
        D_800C08C1 = 0;
        D_800BBA15 = 0;
        D_800C0E08 = 0;
        D_800B5872 = 255;
        D_800BB024 = 2;
        D_800BBA1C = 0;
        D_800C0DEC = 0;
        D_800BFB84 = 0;
        D_800B5954 = 224;
        D_800C0958 = 224;
        D_800C08C0 = 224;
        D_800C06B0 = 255;
        D_800B2FE8 = 0;
        D_800BBA68 = 0;

        if (!D_800BB4C8) {
            load_music_track(D_800BB9D0 + 21);
            show_title_cards(&D_80086C18[D_800BB9D0], 1, 30, 150, 25, NULL);
            stop_episode_music();
        }
        clear_script_buffers();
        heap_fill(D_800B2E48, sizeof(D_800B2E48), 0);
        for (i = 0; i < 19; i++) {
            heap_fill(&D_800B9980[i], sizeof(RoomScriptState), 0);
        }
        if (!initialize_inventory()) {
            continue;
        }
        D_800BBADC = LOAD_ROOM_BLOCK(D_80086B78[D_800BB9D0]);
        if (D_800BBADC == NULL) {
            goto release_inventory;
        }
        relocate_text_directory(D_800BBADC);
        D_800C15A8 = LOAD_ROOM_BLOCK(D_80086B58[D_800BB9D0]);
        if (D_800C15A8 == NULL) {
            goto release_text;
        }
        relocate_text_directory(D_800C15A8);
        D_800C06BC = LOAD_ROOM_BLOCK(D_80086B98[D_800BB9D0]);
        if (D_800C06BC == NULL) {
            goto release_scripts;
        }
        /* The path block has both a name index and a packed spline set. */
        relocate_text_directory(D_800C06BC);
        if (!initialize_splines((SplineSet *)D_800C06BC)) {
            goto release_paths;
        }
        if (!index_episode_pickups()) {
            goto release_lengths;
        }

        D_800B2E44 = 0;
        D_800BAFE0 = 0;
        D_800C0BA2 = 0;
        D_800BB16C = 0;
        D_800BFB68 = 255;
        D_800B2FC4 = 0;
        D_800BB098 = 0;
        if (!D_800BB4C8) {
            D_80094864 = resolve_text_key(D_800C15A8, D_80086BB8[D_800BB9D0]);
            if (D_80094864 != NULL) {
                initialize_script(D_80094864, NULL, D_800B2E48, 0, 0, 0, NULL);
            }
        }
        D_800BBB0C = 0;
        if (D_800BB0B4) {
            D_800BB0B4 = 0;
            unpack_episode_save();
            save_episode_checkpoint();
        }
        D_800BB2B0 = 0;
        run_episode_rooms();
        release_pickup_bits();

    release_lengths:
        free_spline_lengths((SplineSet *)D_800C06BC);
    release_paths:
        resource_deallocate(D_800C06BC);
    release_scripts:
        resource_deallocate(D_800C15A8);
    release_text:
        resource_deallocate(D_800BBADC);
    release_inventory:
        clear_inventory();
    }
    stop_episode_music();
}
