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

extern EpisodeRooms gEpisodeRooms[];
extern RoomSetup *gRoomSetup;
extern void *gActiveMesh;
extern ScreenSprite *gHorizonSprite;
extern s32 gRoomIndex, gDemoActive, gRestoreCheckpoint, gExitEpisode;
extern s32 gLoadSaveRequested, gReturnToTitle, gExitRoom;
extern char *gDemoCutscene;

extern s32 start_named_cutscene(const char *name);

s32 reset_room_runtime(void);
void release_room_actors(void);
s32 spawn_room_actors(RoomSetup *room, SpawnHandler *handlers);
s32 populate_room(s32 index);
s32 index_episode_pickups(void);
s32 load_room_blocks(s32 index);
void release_room_blocks(void);
s32 enter_room(s32 index);
void reset_room_events(RoomScriptState *state);
void leave_room(void);
s32 find_room_index(const char *name);
s32 run_episode_rooms(void);
s32 run_room_loop(void);

extern s32 gNewGameRequested, gCreditsRequested;
extern s32 gCutsceneActive, gCutsceneTrackReady, gPlayerActionBusy;
extern s32 gHorizonOffset;
extern char gHorizonName[], gPreviousRoomName[];

#endif
