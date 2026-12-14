#include "room_inventory.h"

void clear_inventory(void)
{
    if (gInventoryFlags) {
        resource_deallocate(gInventoryFlags);
        gInventoryFlags = NULL;
    }
    if (gSavedInventoryFlags) {
        resource_deallocate(gSavedInventoryFlags);
        gSavedInventoryFlags = NULL;
    }
    gInventoryCount = 0;
}
