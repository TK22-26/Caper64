#include "room_runtime.h"

typedef struct {
    char name[16];
    RoomPoint angles, reserved, position;
} RoomEntrance;

typedef struct {
    RoomPoint position, angles;
    /* Eight bytes before saved registers. No access establishes their type. */
    u8 reserved18[8];
} PlayerSpawn;

extern SpawnHandler D_80084A70[];
extern RoomScript *D_80094860;
extern ScreenSprite *D_800948B0[8], *D_800948A8;
extern char D_80093104[], D_80093110[], D_8009311C[], D_80093128[], D_80093134[];
extern char D_80093140[], D_8009314C[], D_80093158[], D_80093164[];
extern void *resource_load_secondary(void *catalog, const char *name);
extern RoomEntrance *find_mesh_record_52(void *mesh, char *name);
extern RoomPlayer *create_player(void *spawn);
extern void *object_create_index(RoomActor *actors);

s32 populate_room(s32 index) {
    PlayerSpawn spawn;
    RoomEntrance *entrance;

    if (!reset_room_runtime()) {
        return 0;
    }
    D_800948B0[0] = resource_load_secondary(D_800C0D88, D_80093104);
    D_800948B0[1] = resource_load_secondary(D_800C0D88, D_80093110);
    D_800948B0[2] = resource_load_secondary(D_800C0D88, D_8009311C);
    D_800948B0[3] = resource_load_secondary(D_800C0D88, D_80093128);
    D_800948B0[4] = resource_load_secondary(D_800C0D88, D_80093134);
    D_800948B0[5] = resource_load_secondary(D_800C0D88, D_80093140);
    D_800948B0[6] = resource_load_secondary(D_800C0D88, D_8009314C);
    D_800948B0[7] = resource_load_secondary(D_800C0D88, D_80093158);
    D_800948A8 = resource_load_secondary(D_800C0D88, D_80093164);

    entrance = find_mesh_record_52(D_800B7960, D_800BB028);
    if (entrance == NULL) {
        return 0;
    }
    spawn.position = entrance->position;
    spawn.angles = entrance->angles;
    create_player(&spawn);
    if (spawn_room_actors(D_800BB010, D_80084A70)) {
        if (!D_800BB4C8) {
            D_80094860 = resolve_text_key(D_800C15A8, D_800C0DD8);
            if (D_80094860 != NULL) {
                initialize_script(D_80094860, NULL, &D_800B9980[index], 0, 0, 0, NULL);
            }
        }
        resource_deallocate(D_800BB010);
        D_800BB010 = NULL;
        D_800B2FF0 = object_create_index(D_800C026C[0]);
        if (D_800B2FF0 != NULL) {
            return 1;
        }
    }
    return 0;
}
