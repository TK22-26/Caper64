#include "game_dialogue.h"
#include "scheduler.h"
#include "screen_graphics.h"

enum { BUTTON_R = 0x10, BUTTON_START = 0x1000, BUTTON_Z = 0x2000 };
enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };

extern RoomScript *D_80094864, *D_80094860;
extern char D_800B2FD8[];
extern s32 D_800B3280, D_800BB004, D_800C02D0, D_800BB2A0, D_800BAFF0, D_800BB170;
extern void *D_800BFB80;

extern void suspend_sound_sources(void);
extern void resume_sound_sources(void);
extern void update_sound_sources(void);
extern s32 poll_audio_transitions(void);
extern void music_stop_group(s32 group, s32 fade);
extern void resource_evict_secondary(void *catalog, void *texture);
extern void *resource_load_secondary(void *catalog, const char *name);
extern void open_options_menu(void);
extern void show_credits(s32 mode);
extern void inventory_screen(void);
extern s32 update_room_script(RoomScript *script, RoomActor *body, RoomScriptState *state,
                             s32 trigger, s32 direction, s32 value, RoomActor *other);
extern void object_update_all(void);
extern s32 draw_game_frame(s32 frame);

s32 run_room_loop(void) {
    void *message;
    s32 options = 0;
    s32 inventory = 0;
    s32 pendingFrames = 0;
    s32 audioBusy = 0;

    D_800BB2A0 = 0;
    while (receive_message(&D_800C07C8, &message, NO_BLOCK) == -1) {}
    while (!D_800BFB88 || pendingFrames || D_800B2E44) {
        if (D_800BFB88) {
            options = 0;
            inventory = 0;
        }

        /* Both menus wait for the outstanding display lists to finish. */
        if (!D_800BFB88 && options && !pendingFrames) {
            options = 0;
            if (D_800BFB80 && D_800B3280) {
                music_set_volume(D_800B3280, 0);
            }
            suspend_sound_sources();
            if (D_800B2E40) {
                resource_evict_secondary(D_800C0D88, D_800B2E40);
            }
            open_options_menu();
            if (D_800BB004) {
                D_800BB004 = 0;
                show_credits(1);
            }
            if (D_800B2E40) {
                D_800B2E40 = resource_load_secondary(D_800C0D88, D_800B2FD8);
            }
            if (!D_800BFB88) {
                resume_sound_sources();
            }
            if (D_800BFB80 && D_800B3280 && !D_800BFB88) {
                music_set_volume(D_800B3280, 128);
            }
        }
        if (!D_800BFB88 && inventory && !pendingFrames) {
            inventory = 0;
            inventory_screen();
        }

        receive_message(&D_800C07C8, &message, BLOCK);
        switch (*(s16 *)message) {
            case RETRACE:
                if (!(D_800C02D0 & 1)) {
                    audioBusy = poll_audio_transitions();
                }
                if ((!D_800BFB88 || D_800B2E44) && !options && !inventory && !(D_800C02D0 & 1)) {
                    D_800BAFC0 = D_800BFB50;
                    controller_copy_input(&D_800BFB50);
                    if (!D_800B2E44 && !D_800BFB68 && !D_800BB014 && !D_800BAFF0 &&
                        (D_800BFB50.buttons & BUTTON_START) && !(D_800BAFC0.buttons & BUTTON_START) &&
                        !D_800BFB88 && !D_800BB170 && !inventory && !audioBusy) {
                        options = 1;
                    }
                    if (!D_800B2E44 && !D_800BFB68 && !D_800BB014 && !D_800BAFF0 &&
                        (((D_800BFB50.buttons & BUTTON_Z) && !(D_800BAFC0.buttons & BUTTON_Z)) ||
                         ((D_800BFB50.buttons & BUTTON_R) && !(D_800BAFC0.buttons & BUTTON_R))) &&
                        !D_800BFB88 && !D_800BB170 && !options) {
                        inventory = 1;
                    }
                    update_dialogue_input(&D_800BFB50, &D_800BAFC0, pendingFrames);
                    if (!D_800BFB88 && !options && !inventory) {
                        if (!D_800BAFF0 && D_800BB014 != 3) {
                            if (D_80094864) {
                                update_script(D_80094864, NULL, D_800B2E48, 0, 0, 0, NULL);
                            }
                            if (D_80094860) {
                                update_room_script(D_80094860, NULL, &D_800B9980[D_800BB0C0],
                                                   0, 0, 0, NULL);
                            }
                        }
                        object_update_all();
                        update_sound_sources();
                    }
                    D_800BB2A0++;
                    if (pendingFrames < 2) {
                        begin_scene_list(D_800BB7F0, 1);
                        draw_game_frame(0);
                        pendingFrames++;
                        submit_scene_list(&D_800C07C8);
                    }
                }
                D_800C02D0++;
                D_800BBA68++;
                break;
            case FRAME_DONE:
                pendingFrames--;
                break;
            case PRE_NMI:
                music_stop_group(3, 0);
                pendingFrames += 3;
                D_800BFB88 = 1;
                D_800BFDA8 = 1;
                break;
        }
    }
    D_800BFDA8 = 0;
    return 1;
}
