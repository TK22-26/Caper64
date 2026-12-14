#include "room_inventory.h"

void save_inventory_snapshot(void)
{
    gSavedItemId = gSelectedItemId;
    gSavedInventoryCount = gInventoryCount;
    if (gInventoryFlags) {
        resource_copy_bytes(gInventoryFlags, gSavedInventoryFlags, gInventoryCount);
    }
}
