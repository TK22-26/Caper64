#include "room_inventory.h"

void release_inventory_buffers(void)
{
    if (D_800B595C) {
        resource_deallocate(D_800B595C);
        D_800B595C = NULL;
    }
    if (D_800B587C) {
        resource_deallocate(D_800B587C);
        D_800B587C = NULL;
    }
}
