#include "room_inventory.h"

s32 item_absent(const char *name)
{
    s32 i, index = 0;
    s32 found = 0;
    s32 matches = 0;

    for (i = 0; !found && i < D_800B3310; i++) {
        if (!compare_strings(name, D_800BFB28[i])) {
            found = 1;
            index = i;
        }
    }
    if (found) {
        if ((D_800B595C[index] & 15) == ITEM_ABSENT) {
            matches = 1;
        }
    }
    return matches;
}
