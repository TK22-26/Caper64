#include "room_inventory.h"

s32 has_inventory_items(void)
{
    s32 found = 0;
    s32 i;
    for (i = 0; !found && i < gInventoryCount; i++) {
        if ((gInventoryFlags[i] & 15) == ITEM_HELD) {
            found = 1;
        }
    }
    return found;
}
