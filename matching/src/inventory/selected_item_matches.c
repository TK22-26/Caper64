#include "room_inventory.h"
#include "game_strings.h"

s32 selected_item_matches(const char *name)
{
    s32 match;

    if (gSelectedItemId < 0) {
        match = 0;
    } else {
        match = !compare_strings(name, gInventoryItemNames[gSelectedItemId]);
    }
    return match;
}
