#include "room_runtime.h"
#include "room_inventory.h"
#include "screen_graphics.h"
#include "screen_text.h"
#include "sdk/timers.h"

extern s32 gLightScale, gFogStartScale, gRetraceCounter;
extern s32 gCutsceneActive, gCutsceneTrackReady, gPlayerActionBusy;

s32 reset_room_runtime(void) {
    s32 i;

    set_random_seed((u32)read_system_time());
    load_triangle_mesh(gRoomMesh);
    gLightScale = 4096;
    gFogStartScale = 4096;
    gRetraceCounter = 0;
    gHorizonSprite = NULL;
    gCutsceneDirectors[0] = NULL;
    gRoomActorList[0] = NULL;
    gRoomProps[0] = NULL;
    gItemPreviewList[0] = NULL;
    gRoomObjectIndex = NULL;
    gObjectUpdateHead = NULL;
    gCutsceneActive = 0;
    gCutsceneTrackReady = 0;
    gPlayerActionBusy = 0;
    gActiveMesh = gRoomMesh;
    initialize_perspective(0x2AA, 0x1555, 50, 4096, 480, 240, 0, 0, gRoomViewport);
    for (i = 17; i >= 0; i--) {
        gActorGroups[i] = NULL;
    }
    gExitRoom = 0;
    gItemPreview = (RoomActor *)create_item_preview();
    if (gItemPreview != NULL) {
        bind_font_textures();
        return 1;
    }
    return 0;
}
