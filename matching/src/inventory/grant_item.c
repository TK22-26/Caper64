#include "room_inventory.h"

void grant_item(const char *name)
{
    s32 i, index = 0;
    s32 found = 0;

    for (i = 0; !found && i < D_800B3310; i++) {
        if (!compare_strings(name, D_800BFB28[i])) {
            index = i;
            found = 1;
        }
    }
    if (found) {
        D_800B595C[index] = (D_800B595C[index] & 0xF0) | ITEM_HELD;
        D_800B3294 = index;
    }
}
