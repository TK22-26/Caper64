#include "room_runtime.h"

extern s32 gSceneLightCount;

s32 spawn_room_actors(RoomSetup *room, SpawnHandler *handlers) {
    RoomSpawns *spawns;
    RoomSpawn *entry;
    u32 count, i, pickup;
    /* Retail keeps this flag clear even when a model cannot be loaded. */
    s32 failed = 0;

    room = (RoomSetup *)((u8 *)room + (room->count * 12 + sizeof(RoomSetup)));
    spawns = (RoomSpawns *)room;
    count = *(u32 *)spawns;
    gSceneLightCount = 3;
    pickup = gEpisodeRooms[gEpisodeIndex].pickupStarts[gRoomIndex];
    entry = spawns->entries;
    for (i = 0; !failed && i < count; entry++, i++) {
        if (entry->kind == 2) {
            entry->id = pickup++;
        }
        if (resource_load_models(gResourceCatalog, entry->model)) {
            handlers[entry->kind](entry);
        }
    }
    return !failed;
}
