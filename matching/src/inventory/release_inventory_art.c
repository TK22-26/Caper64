#include "room_inventory.h"
#include "room_text.h"

void release_inventory_art(void)
{
    if (gSharedTextDirectory) {
        resource_deallocate(gSharedTextDirectory);
        gSharedTextDirectory = NULL;
    }
    if (gInspectionTextDirectory) {
        resource_deallocate(gInspectionTextDirectory);
        gInspectionTextDirectory = NULL;
    }
    if (gItemTextDirectory) {
        resource_deallocate(gItemTextDirectory);
        gItemTextDirectory = NULL;
    }
}
