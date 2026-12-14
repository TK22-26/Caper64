#include "game_dialogue.h"
#include "screen_graphics.h"
#include "audio_transition.h"
#include "sdk/timers.h"
#include "room_inventory.h"
#include "startup.h"

extern u32 gCourageBarWidth;
extern u8 gPreviousRoomName;
extern u8 gHudSpriteRed, gHudSpriteGreen, gHudSpriteBlue, gHudSpriteAlpha;
extern char *gEpisodeTitleCards[], *gEpisodeScriptNames[];
extern RoomBlock gTextBlocks[], gScriptBlocks[], gPathBlocks[];
extern RoomTextDirectory *gEpisodeText, *gEpisodePaths;
extern RoomScript *gEpisodeScript;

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

    gReturnToTitle = 0;
    resource_flush_catalog(gResourceCatalog);
    begin_episode_clock();
    while (!gReturnToTitle) {
        gCourageRedMin = 128;
        gCourageRed = 129;
        gCourageBarWidth = 0;
        gCourageGreenMin = 0;
        gCourageBlueMin = 0;
        gCourageAlphaMin = 0;
        gCourageRedMax = 224;
        gCourageGreenMax = 0;
        gCourageBlueMax = 0;
        gCourageAlphaMax = 0;
        gCourageGreen = 0;
        gCourageBlue = 0;
        gCourageAlpha = 255;
        gCourageRedStep = 2;
        gCourageGreenStep = 0;
        gCourageBlueStep = 0;
        gCourageAlphaStep = 0;
        gHudSpriteRed = 224;
        gHudSpriteGreen = 224;
        gHudSpriteBlue = 224;
        gHudSpriteAlpha = 255;
        gCourageBoostActive = 0;
        gEpisodeTicks = 0;

        if (!gDemoActive) {
            load_music_track(gEpisodeIndex + 21);
            show_title_cards(&gEpisodeTitleCards[gEpisodeIndex], 1, 30, 150, 25, NULL);
            stop_episode_music();
        }
        clear_script_buffers();
        heap_fill(gEpisodeScriptState, sizeof(gEpisodeScriptState), 0);
        for (i = 0; i < 19; i++) {
            heap_fill(&gRoomScriptStates[i], sizeof(RoomScriptState), 0);
        }
        if (!initialize_inventory()) {
            continue;
        }
        gEpisodeText = LOAD_ROOM_BLOCK(gTextBlocks[gEpisodeIndex]);
        if (gEpisodeText == NULL) {
            goto release_inventory;
        }
        relocate_text_directory(gEpisodeText);
        gEpisodeScripts = LOAD_ROOM_BLOCK(gScriptBlocks[gEpisodeIndex]);
        if (gEpisodeScripts == NULL) {
            goto release_text;
        }
        relocate_text_directory(gEpisodeScripts);
        gEpisodePaths = LOAD_ROOM_BLOCK(gPathBlocks[gEpisodeIndex]);
        if (gEpisodePaths == NULL) {
            goto release_scripts;
        }
        /* The path block has both a name index and a packed spline set. */
        relocate_text_directory(gEpisodePaths);
        if (!initialize_splines((SplineSet *)gEpisodePaths)) {
            goto release_paths;
        }
        if (!index_episode_pickups()) {
            goto release_lengths;
        }

        gFadeFramesLeft = 0;
        gFadeRed = 0;
        gFadeGreen = 0;
        gFadeBlue = 0;
        gFadeAlpha = 255;
        gFadeAlphaQ16 = 0;
        gFadeStepQ16 = 0;
        if (!gDemoActive) {
            gEpisodeScript = resolve_text_key(gEpisodeScripts, gEpisodeScriptNames[gEpisodeIndex]);
            if (gEpisodeScript != NULL) {
                initialize_script(gEpisodeScript, NULL, gEpisodeScriptState, 0, 0, 0, NULL);
            }
        }
        gExitEpisode = 0;
        if (gLoadSaveRequested) {
            gLoadSaveRequested = 0;
            unpack_episode_save();
            save_episode_checkpoint();
        }
        gPreviousRoomName = 0;
        run_episode_rooms();
        release_pickup_bits();

    release_lengths:
        free_spline_lengths((SplineSet *)gEpisodePaths);
    release_paths:
        resource_deallocate(gEpisodePaths);
    release_scripts:
        resource_deallocate(gEpisodeScripts);
    release_text:
        resource_deallocate(gEpisodeText);
    release_inventory:
        clear_inventory();
    }
    stop_episode_music();
}
