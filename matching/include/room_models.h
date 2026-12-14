#ifndef CAPER_ROOM_MODELS_H
#define CAPER_ROOM_MODELS_H

#include "room_actors.h"
#include "scene_lists.h"

typedef ModelTree RoomModel;

typedef struct {
    char model[16], clip[16], script[16];
    s32 kind;
    u32 value, id;
    u8 reserved3C[0x20];
    RoomPoint angles, scale, position;
    u8 reserved80[0x78];
} RoomSpawn;

typedef SceneUpdate RoomUpdate;
typedef SceneContact RoomContact;
typedef ScenePosition RoomPosition;

/* All spawn handlers return the common first member of the new actor. */
typedef RoomActor *(*SpawnHandler)(RoomSpawn *spawn);
RoomActor *create_room_prop(RoomSpawn *spawn);
RoomActor *create_script_actor(RoomSpawn *spawn);
RoomActor *spawn_snack(RoomSpawn *spawn);
extern SpawnHandler gRoomSpawnHandlers[4];

#endif
