#include "room_inventory.h"

void restore_inventory_snapshot(void)
{
    gSelectedItemId = gSavedItemId;
    gInventoryCount = gSavedInventoryCount;
    if (gInventoryFlags) {
        resource_copy_bytes(gSavedInventoryFlags, gInventoryFlags, gInventoryCount);
    }
}
