#include "room_runtime.h"

typedef MeshRecord52 RoomEntrance;

typedef struct {
    RoomPoint position, angles;
    /* Eight bytes before saved registers. No access establishes their type. */
    u8 reserved18[8];
} PlayerSpawn;

extern SpawnHandler gRoomSpawnHandlers[];
extern RoomScript *gRoomScript;
extern ScreenSprite *gCourageSprites[8], *gCourageHudSprite;
extern char gCourageSprite0Key[], gCourageSprite1Key[];
extern char gCourageSprite2Key[], gCourageSprite3Key[], gCourageSprite4Key[];
extern char gCourageSprite5Key[], gCourageSprite6Key[], gCourageSprite7Key[], gCourageHudKey[];

s32 populate_room(s32 index) {
    PlayerSpawn spawn;
    RoomEntrance *entrance;

    if (!reset_room_runtime()) {
        return 0;
    }
    gCourageSprites[0] = resource_load_secondary(gResourceCatalog, gCourageSprite0Key);
    gCourageSprites[1] = resource_load_secondary(gResourceCatalog, gCourageSprite1Key);
    gCourageSprites[2] = resource_load_secondary(gResourceCatalog, gCourageSprite2Key);
    gCourageSprites[3] = resource_load_secondary(gResourceCatalog, gCourageSprite3Key);
    gCourageSprites[4] = resource_load_secondary(gResourceCatalog, gCourageSprite4Key);
    gCourageSprites[5] = resource_load_secondary(gResourceCatalog, gCourageSprite5Key);
    gCourageSprites[6] = resource_load_secondary(gResourceCatalog, gCourageSprite6Key);
    gCourageSprites[7] = resource_load_secondary(gResourceCatalog, gCourageSprite7Key);
    gCourageHudSprite = resource_load_secondary(gResourceCatalog, gCourageHudKey);

    entrance = find_mesh_record_52(gActiveMesh, gEntranceName);
    if (entrance == NULL) {
        return 0;
    }
    spawn.position = entrance->position;
    spawn.angles = entrance->angles;
    create_player(&spawn);
    if (spawn_room_actors(gRoomSetup, gRoomSpawnHandlers)) {
        if (!gDemoActive) {
            gRoomScript = resolve_text_key(gEpisodeScripts, gRoomName);
            if (gRoomScript != NULL) {
                initialize_script(gRoomScript, NULL, &gRoomScriptStates[index], 0, 0, 0, NULL);
            }
        }
        resource_deallocate(gRoomSetup);
        gRoomSetup = NULL;
        gRoomObjectIndex = object_create_index(gRoomProps[0]);
        if (gRoomObjectIndex != NULL) {
            return 1;
        }
    }
    return 0;
}
