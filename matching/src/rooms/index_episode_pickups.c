#include "room_runtime.h"

s32 index_episode_pickups(void) {
    u32 pickups = 0;
    u32 room;
    u32 i, count;
    RoomSpawns *spawns;
    RoomSpawn *entry;

    for (room = 0; room < gEpisodeRooms[gEpisodeIndex].roomCount; room++) {
        gRoomSetup = LOAD_ROOM_BLOCK(gEpisodeRooms[gEpisodeIndex].scripts[room]);
        if (gRoomSetup != NULL) {
            spawns = (RoomSpawns *)(gRoomSetup->records + gRoomSetup->count * 12);
            entry = spawns->entries;
            count = spawns->count;
            gEpisodeRooms[gEpisodeIndex].pickupStarts[room] = pickups;
            for (i = 0; i < count; i++, entry++) {
                if (entry->kind == 2) {
                    pickups++;
                }
            }
            resource_deallocate(gRoomSetup);
            gRoomSetup = NULL;
        }
    }
    return allocate_pickup_bits(pickups) != 0;
}
