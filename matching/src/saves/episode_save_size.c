#include "episode_save.h"

u32 episode_save_size(void) {
    u32 size = gPickupBitsetBytes + SAVE_INVENTORY_BASE;
    return size + gInventoryCount;
}
