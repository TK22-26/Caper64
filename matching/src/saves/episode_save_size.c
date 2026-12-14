#include "episode_save.h"
#include "room_inventory.h"

u32 episode_save_size(void) {
    u32 size = gPickupBitsetBytes + SAVE_INVENTORY_BASE;
    return size + gInventoryCount;
}
