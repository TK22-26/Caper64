#include "room_inventory.h"

void release_inventory_models(void)
{
    object_destroy_all(&D_800BB09C);
    if (D_80094DC8) {
        resource_deallocate(D_80094DC4);
    }
}
