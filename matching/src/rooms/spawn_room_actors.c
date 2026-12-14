#include "room_runtime.h"

extern s32 D_800BB9D8;

s32 spawn_room_actors(RoomSetup *room, SpawnHandler *handlers) {
    RoomSpawns *spawns;
    RoomSpawn *entry;
    u32 count, i, pickup;
    /* Retail keeps this flag clear even when a model cannot be loaded. */
    s32 failed = 0;

    room = (RoomSetup *)((u8 *)room + (room->count * 12 + sizeof(RoomSetup)));
    spawns = (RoomSpawns *)room;
    count = *(u32 *)spawns;
    D_800BB9D8 = 3;
    pickup = D_80086BC8[D_800BB9D0].pickupStarts[D_800BB0C0];
    entry = spawns->entries;
    for (i = 0; !failed && i < count; entry++, i++) {
        if (entry->kind == 2) {
            entry->id = pickup++;
        }
        if (resource_load_models(D_800C0D88, entry->model)) {
            handlers[entry->kind](entry);
        }
    }
    return !failed;
}
