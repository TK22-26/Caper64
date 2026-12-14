#ifndef CAPER_ROOM_MODELS_H
#define CAPER_ROOM_MODELS_H

#include "room_actors.h"
#include "scene_lists.h"

typedef struct {
    u32 jointCount;
    u8 reserved04[0x2C];
    u16 segmentCount;
} RoomModel;

typedef struct {
    char model[16], clip[16], script[16];
    s32 kind;
    u32 value, id;
    u8 reserved3C[0x20];
    RoomPoint angles, scale, position;
    u8 reserved80[0x78];
} RoomSpawn;

struct RoomNode {
    u8 reserved00[0x44];
    void **segment;
    RoomActor *owner;
    RoomNode *parent;
    RoomNode *sibling, *child, *previous, *next;
    RoomPoint position;
    RoomPoint angles;
    RoomPoint scale;
    u32 flags;
    RoomModel *model;
    void **segments;
    u8 reserved90[0x34];
    s32 worldX, worldY, worldZ;
};

typedef void (*RoomUpdate)(RoomActor *);
typedef s32 (*RoomContact)(RoomActor *, RoomActor *);
typedef void (*RoomPosition)(RoomActor *, RoomPoint *);

void *object_create(void *list, s32 kind, RoomUpdate update, RoomContact contact,
                    RoomUpdate release, RoomPosition position, u32 extraBytes);
void object_compute_radius(RoomActor *actor);
void object_build_transforms(RoomActor *actor);
void object_clear_nodes(RoomActor *actor);
RoomModel *resource_load_models(void *archive, const char *name);
void *resource_load_commands(void *archive, const char *name);
s32 resource_populate_nodes(void *archive, RoomActor *actor, RoomModel *model,
                            void *joints, void *parent);
char *copy_string(char *destination, const char *source);
s32 compare_strings(const char *left, const char *right);

#endif
