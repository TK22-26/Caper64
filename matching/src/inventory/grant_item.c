#include "room_inventory.h"
#include "game_strings.h"

void grant_item(const char *name)
{
    s32 i, index = 0;
    s32 found = 0;

    for (i = 0; !found && i < gInventoryCount; i++) {
        if (!compare_strings(name, gInventoryItemNames[i])) {
            index = i;
            found = 1;
        }
    }
    if (found) {
        gInventoryFlags[index] = (gInventoryFlags[index] & 0xF0) | ITEM_HELD;
        gLastAcquiredItemId = index;
    }
}
