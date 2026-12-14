#include "episode_save.h"

s32 pickup_available(u32 id) {
    u32 mask = 1 << (id & 7);
    if (D_800948F4[id >> 3] & mask) {
        return 0;
    }
    return 1;
}
