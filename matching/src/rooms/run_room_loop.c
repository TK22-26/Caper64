#include "game_dialogue.h"
#include "scheduler.h"
#include "screen_graphics.h"
#include "room_pak.h"
#include "audio_transition.h"
#include "credits.h"
#include "scene_view.h"
#include "sequence/playback.h"
#include "room_inventory.h"

enum { BUTTON_R = 0x10, BUTTON_START = 0x1000, BUTTON_Z = 0x2000 };
enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };

extern RoomScript *gEpisodeScript, *gRoomScript;
extern char gHorizonName[];
extern s32 gSongHandle, gCreditsRequested, gRetraceCounter, gRoomTick, gCutsceneActive, gPlayerActionBusy;
extern void *gSongData;

s32 run_room_loop(void) {
    void *message;
    s32 options = 0;
    s32 inventory = 0;
    s32 pendingFrames = 0;
    s32 audioBusy = 0;

    gRoomTick = 0;
    while (receive_message(&gFrameQueue, &message, NO_BLOCK) == -1) {}
    while (!gExitRoom || pendingFrames || gFadeFramesLeft) {
        if (gExitRoom) {
            options = 0;
            inventory = 0;
        }

        /* Both menus wait for the outstanding display lists to finish. */
        if (!gExitRoom && options && !pendingFrames) {
            options = 0;
            if (gSongData && gSongHandle) {
                music_set_volume(gSongHandle, 0);
            }
            suspend_sound_sources();
            if (gHorizonSprite) {
                resource_evict_secondary(gResourceCatalog, gHorizonSprite);
            }
            open_options_menu();
            if (gCreditsRequested) {
                gCreditsRequested = 0;
                show_credits(1);
            }
            if (gHorizonSprite) {
                gHorizonSprite = resource_load_secondary(gResourceCatalog, gHorizonName);
            }
            if (!gExitRoom) {
                resume_sound_sources();
            }
            if (gSongData && gSongHandle && !gExitRoom) {
                music_set_volume(gSongHandle, 128);
            }
        }
        if (!gExitRoom && inventory && !pendingFrames) {
            inventory = 0;
            inventory_screen();
        }

        receive_message(&gFrameQueue, &message, BLOCK);
        switch (*(s16 *)message) {
            case RETRACE:
                if (!(gRetraceCounter & 1)) {
                    audioBusy = poll_audio_transitions();
                }
                if ((!gExitRoom || gFadeFramesLeft) && !options && !inventory && !(gRetraceCounter & 1)) {
                    gPrevPad = gPad;
                    controller_copy_input(&gPad);
                    if (!gFadeFramesLeft && !gFadeAlpha && !gHudMode && !gCutsceneActive &&
                        (gPad.buttons & BUTTON_START) && !(gPrevPad.buttons & BUTTON_START) &&
                        !gExitRoom && !gPlayerActionBusy && !inventory && !audioBusy) {
                        options = 1;
                    }
                    if (!gFadeFramesLeft && !gFadeAlpha && !gHudMode && !gCutsceneActive &&
                        (((gPad.buttons & BUTTON_Z) && !(gPrevPad.buttons & BUTTON_Z)) ||
                         ((gPad.buttons & BUTTON_R) && !(gPrevPad.buttons & BUTTON_R))) &&
                        !gExitRoom && !gPlayerActionBusy && !options) {
                        inventory = 1;
                    }
                    update_dialogue_input(&gPad, &gPrevPad, pendingFrames);
                    if (!gExitRoom && !options && !inventory) {
                        if (!gCutsceneActive && gHudMode != 3) {
                            if (gEpisodeScript) {
                                update_script(gEpisodeScript, NULL, gEpisodeScriptState, 0, 0, 0, NULL);
                            }
                            if (gRoomScript) {
                                update_room_script(gRoomScript, NULL, &gRoomScriptStates[gRoomIndex],
                                                   0, 0, 0, NULL);
                            }
                        }
                        object_update_all();
                        update_sound_sources();
                    }
                    gRoomTick++;
                    if (pendingFrames < 2) {
                        begin_scene_list(gRoomViewport, 1);
                        draw_game_frame(0);
                        pendingFrames++;
                        submit_scene_list(&gFrameQueue);
                    }
                }
                gRetraceCounter++;
                gEpisodeTicks++;
                break;
            case FRAME_DONE:
                pendingFrames--;
                break;
            case PRE_NMI:
                music_stop_group(3, 0);
                pendingFrames += 3;
                gExitRoom = 1;
                gStopObjectUpdates = 1;
                break;
        }
    }
    gStopObjectUpdates = 0;
    return 1;
}
