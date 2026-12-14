#include "room_inventory.h"

s32 load_inventory(s32 count, ItemName *names, const u8 *initial)
{
    s32 loaded;

    D_800B3310 = count;
    D_800B595C = resource_allocate_clear(count);
    if (!D_800B595C) {
        return 0;
    }
    D_800B587C = resource_allocate_clear(D_800B3310);
    if (D_800B587C) {
        resource_copy_bytes(initial, D_800B595C, D_800B3310);
        resource_copy_bytes(initial, D_800B587C, D_800B3310);
        D_800BFB28 = names;
        loaded = 1;
    } else {
        resource_deallocate(D_800B595C);
        loaded = 0;
    }
    return loaded;
}
