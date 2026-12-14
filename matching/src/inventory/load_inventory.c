#include "room_inventory.h"

s32 load_inventory(s32 count, ItemName *names, const u8 *initial)
{
    s32 loaded;

    gInventoryCount = count;
    gInventoryFlags = resource_allocate_clear(count);
    if (!gInventoryFlags) {
        return 0;
    }
    gSavedInventoryFlags = resource_allocate_clear(gInventoryCount);
    if (gSavedInventoryFlags) {
        resource_copy_bytes(initial, gInventoryFlags, gInventoryCount);
        resource_copy_bytes(initial, gSavedInventoryFlags, gInventoryCount);
        gInventoryItemNames = names;
        loaded = 1;
    } else {
        resource_deallocate(gInventoryFlags);
        loaded = 0;
    }
    return loaded;
}
