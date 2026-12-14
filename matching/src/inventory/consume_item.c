#include "room_inventory.h"

void consume_item(const char *name)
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
        if (D_800C0BA4 == index) {
            D_800C0BA4 = -1;
        }
        if (D_800B3294 == index) {
            D_800B3294 = -1;
        }
        D_800B796C = index;
        D_800B595C[index] = (D_800B595C[index] & 0xF0) | ITEM_SPENT;
    }
}
