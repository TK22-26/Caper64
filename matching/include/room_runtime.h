#ifndef CAPER_ROOM_RUNTIME_H
#define CAPER_ROOM_RUNTIME_H

#include "episode_save.h"
#include "room_text.h"

typedef struct {
    u32 start, end;
} RoomBlock;

#define LOAD_ROOM_BLOCK(block) load_rom_block((block).start, (block).end - (block).start)

typedef struct {
    RoomBlock *scripts, *meshes;
    u32 *pickupStarts;
    u32 roomCount;
    char **names;
} EpisodeRooms;

/* Each variable-length room header precedes a count and fixed-size spawns. */
typedef struct {
    u32 count;
    u8 reserved04[16];
    u8 records[0];
} RoomSetup;

/* Each 0xF8-byte spawn includes the model, clip and script names. */

typedef struct {
    u32 count;
    RoomSpawn entries[0];
} RoomSpawns;

typedef void (*SpawnHandler)(RoomSpawn *spawn);

extern EpisodeRooms D_80086BC8[];
extern RoomSetup *D_800BB010;
extern void *D_800B2F70, *D_800B7960;
extern ScreenSprite *D_800B2E40;
extern s32 D_800BB0C0, D_800BB4C8, D_800BB9E8, D_800BBB0C, D_800BFDA8;
extern s32 D_800BB0B4, D_800BB0E8, D_800BFB88;
extern char *D_800BFB20;

extern s32 compare_strings(const char *left, const char *right);
extern void resource_flush_catalog(void *catalog);
extern RoomTextDirectory *D_800C15A8;
extern void release_sound_source(SoundSource *source);
extern void object_release_index(void *index);
extern void object_destroy_all(RoomActor **list);
extern s32 start_named_cutscene(const char *name);

s32 bind_font_textures(void);
s32 reset_room_runtime(void);
void release_room_actors(void);
s32 spawn_room_actors(RoomSetup *room, SpawnHandler *handlers);
s32 populate_room(s32 index);
s32 index_episode_pickups(void);
s32 load_room_blocks(s32 index);
void release_room_blocks(void);
s32 enter_room(s32 index);
void reset_room_events(RoomScriptState *state);
void reset_episode_events(void);
void leave_room(void);
s32 find_room_index(const char *name);
s32 run_episode_rooms(void);
s32 run_room_loop(void);

#endif
