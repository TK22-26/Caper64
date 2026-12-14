#include "room_inventory.h"

s32 selected_item_matches(const char *name)
{
    s32 match;

    if (D_800C0BA4 < 0) {
        match = 0;
    } else {
        match = !compare_strings(name, D_800BFB28[D_800C0BA4]);
    }
    return match;
}
