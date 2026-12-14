#include "room_runtime.h"
#include "room_inventory.h"
#include "startup.h"

extern s32 gControlStyle, gCourageBoostActive, gNewGameRequested, gSongHandle;
extern s32 gCutsceneActive, gCreditsRequested, gPlayerActionBusy, D_800C08C4, gCutsceneTrackReady;
extern u8 gFadeAlpha, gFadeBlue, gFadeGreen, gFadeRed;
extern void *gSongData;
extern ResourceCatalog gCatalogStorage;
extern ScreenViewport gOverlayViewport[], gPreviewViewport[];

void reset_game_globals(void) {
    gResourceCatalog = &gCatalogStorage;
    gCourageBoostActive = 0;
    gControlStyle = 0;
    gStopObjectUpdates = 0;
    gDemoActive = 0;
    gCreditsRequested = 0;
    gNewGameRequested = 0;
    gHorizonSprite = NULL;
    gRoomSetup = NULL;
    gCutsceneDirectors[0] = NULL;
    gRoomActorList[0] = NULL;
    gInventoryModelList = NULL;
    gItemPreviewList[0] = NULL;
    gRoomProps[0] = NULL;
    gRoomObjectIndex = NULL;
    gObjectUpdateHead = NULL;
    D_800C08C4 = 0;
    gCutsceneActive = 0;
    gCutsceneTrackReady = 0;
    gPlayerActionBusy = 0;
    gLoadSaveRequested = 0;
    gSongData = NULL;
    gSongHandle = 0;
    gFadeAlpha = 0;
    gFadeBlue = 0;
    gFadeGreen = 0;
    gFadeRed = 0;

    initialize_perspective(0x2AA, 0x1555, 50, 4096, 480, 240, 0, 0, gOverlayViewport);
    initialize_perspective(0x2AA, 0x1555, 50, 4096, 480, 240, 180, 0, gPreviewViewport);
}
