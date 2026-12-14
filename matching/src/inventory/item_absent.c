#include "room_inventory.h"
#include "game_strings.h"

s32 item_absent(const char *name)
{
    s32 i, index = 0;
    s32 found = 0;
    s32 matches = 0;

    for (i = 0; !found && i < gInventoryCount; i++) {
        if (!compare_strings(name, gInventoryItemNames[i])) {
            found = 1;
            index = i;
        }
    }
    if (found) {
        if ((gInventoryFlags[index] & 15) == ITEM_ABSENT) {
            matches = 1;
        }
    }
    return matches;
}
