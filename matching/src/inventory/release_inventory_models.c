#include "room_inventory.h"

void release_inventory_models(void)
{
    object_destroy_all(&gInventoryModelList);
    if (gCarouselCount) {
        resource_deallocate(gCarouselEntries);
    }
}
