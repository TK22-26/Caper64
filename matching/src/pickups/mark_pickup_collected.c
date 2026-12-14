#include "episode_save.h"

void mark_pickup_collected(u32 id) {
    u32 mask = 1 << (id & 7);
    gCollectedPickupBits[id >> 3] |= mask;
}
