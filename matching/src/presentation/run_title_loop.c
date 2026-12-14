#include "common.h"
#include "resources.h"
#include "screen_graphics.h"
#include "room_pak.h"
#include "audio_transition.h"
#include "credits.h"
#include "game_strings.h"
#include "sdk/video.h"
#include "sequence/playback.h"
#include "room_inventory.h"
#include "room_script.h"
#include "startup.h"

typedef struct {
    char room[16];
    char entrance[16];
    char recording[16];
    s32 episode;
} AttractDemo;

extern u8 gCatalogRomStart[], gSecondaryRomStart[], gCatalogRomEnd[];
extern char *gTitleCardNames[];
extern s32 gTitleCardSkippable[];
extern AttractDemo gAttractDemos[5];
extern u32 gTitleMusicRomStart, gTitleMusicRomEnd;
extern s32 gEffectsVolume, gMusicVolume, gNewGameRequested, gSongHandle;
extern s32 gPlayerCourage, gCreditsRequested, gLoadSaveRequested, gRoomIndex;
extern s32 gDemoActive, gTitlePadCount, gEpisodeIndex, gInitialPadCount, gTitleMusicHandle;
extern char gEntranceName[], gRoomName[], *gDemoCutscene;
extern void *gSongData, *gTitleMusicBuffer;

static inline void roll_credits(void) {
    gCreditsRequested = 0;
    show_credits(0);
    gTitleMusicHandle = gSongHandle;
}

static inline void play_episode(s32 newGame) {
    gCreditsRequested = 0;
    if (newGame) {
        gNewGameRequested = 0;
    }
    defer_voice_stop(gTitleMusicHandle, 0);
    gSongData = NULL;
    gSongHandle = 0;
    gTitleMusicHandle = 0;
    run_episode_loop();
    gSongData = gTitleMusicBuffer;
    gSongHandle = music_start_song(gSongData);
    gTitleMusicHandle = gSongHandle;
    if (gCreditsRequested) {
        roll_credits();
    }
}

void run_title_loop(void *arg) {
    s32 demo = 0;

    gTitlePadCount = gInitialPadCount;
    if (!initialize_game_memory() || !initialize_audio_runtime() || !allocate_graphics_buffers()) {
        return;
    }
    reset_game_globals();
    if (!resource_open_catalog(gResourceCatalog, (u32)gCatalogRomStart,
                               (u32)gCatalogRomEnd - (u32)gCatalogRomStart, (u32)gSecondaryRomStart) ||
        !allocate_script_buffers() || !load_audio_banks() || !load_inventory_art()) {
        return;
    }
    gTitleMusicBuffer = load_rom_block(gTitleMusicRomStart, gTitleMusicRomEnd - gTitleMusicRomStart);
    if (gTitleMusicBuffer == NULL) {
        return;
    }
    gSongData = gTitleMusicBuffer;
    check_tv_standard();
    startup_pak_check();
    vi_set_features(2);
    vi_set_features(8);
    vi_set_features(16);
    vi_set_features(64);
    gMusicVolume = 30;
    gEffectsVolume = 85;
    music_set_master_volume(2, gMusicVolume * 327);
    music_set_master_volume(1, gEffectsVolume * 327);
    show_title_cards(gTitleCardNames, 4, 30, 120, 25, gTitleCardSkippable);
    gSongHandle = music_start_song(gTitleMusicBuffer);
    gTitleMusicHandle = gSongHandle;

    for (;;) {
        gRoomIndex = 0;
        gPlayerCourage = 0;
        gEpisodeIndex = 0;
        gNewGameRequested = 0;
        gLoadSaveRequested = 0;
        gCreditsRequested = 0;
        if (!open_title_menu()) {
            if (gNewGameRequested) {
                play_episode(1);
            } else if (gCreditsRequested) {
                roll_credits();
            } else if (gLoadSaveRequested) {
                play_episode(0);
            }
        } else {
            gSongData = NULL;
            gSongHandle = 0;
            copy_string(gRoomName, gAttractDemos[demo].room);
            copy_string(gEntranceName, gAttractDemos[demo].entrance);
            gDemoCutscene = gAttractDemos[demo].recording;
            gDemoActive = 1;
            gEpisodeIndex = gAttractDemos[demo].episode;
            ++demo;
            run_episode_loop();
            if (demo >= 5) {
                demo = 0;
            }
            gSongHandle = gTitleMusicHandle;
            gSongData = gTitleMusicBuffer;
        }
    }
}
