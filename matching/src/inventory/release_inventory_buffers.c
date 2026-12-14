#include "room_inventory.h"

void release_inventory_buffers(void)
{
    if (gInventoryFlags) {
        resource_deallocate(gInventoryFlags);
        gInventoryFlags = NULL;
    }
    if (gSavedInventoryFlags) {
        resource_deallocate(gSavedInventoryFlags);
        gSavedInventoryFlags = NULL;
    }
}
