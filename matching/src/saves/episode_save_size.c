#include "episode_save.h"

u32 episode_save_size(void) {
    u32 size = D_800948F8 + SAVE_INVENTORY_BASE;
    return size + D_800B3310;
}
