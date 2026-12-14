#include "room_inventory.h"

s32 initialize_inventory(void)
{
    gSelectedItemId = -1;
    gLastAcquiredItemId = -1;
    gLastUsedItemId = -1;
    gInventoryCount = 0;
    gInventoryFlags = NULL;
    return 1;
}
