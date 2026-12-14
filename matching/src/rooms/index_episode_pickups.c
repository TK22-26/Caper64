#include "room_runtime.h"

s32 index_episode_pickups(void) {
    u32 pickups = 0;
    u32 room;
    u32 i, count;
    RoomSpawns *spawns;
    RoomSpawn *entry;

    for (room = 0; room < D_80086BC8[D_800BB9D0].roomCount; room++) {
        D_800BB010 = LOAD_ROOM_BLOCK(D_80086BC8[D_800BB9D0].scripts[room]);
        if (D_800BB010 != NULL) {
            spawns = (RoomSpawns *)(D_800BB010->records + D_800BB010->count * 12);
            entry = spawns->entries;
            count = spawns->count;
            D_80086BC8[D_800BB9D0].pickupStarts[room] = pickups;
            for (i = 0; i < count; i++, entry++) {
                if (entry->kind == 2) {
                    pickups++;
                }
            }
            resource_deallocate(D_800BB010);
            D_800BB010 = NULL;
        }
    }
    return allocate_pickup_bits(pickups) != 0;
}
