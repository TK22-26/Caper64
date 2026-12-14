#include "episode_save.h"

s32 allocate_pickup_bits(u32 count) {
    D_800948F8 = (count + 7) >> 3;
    D_800948F4 = resource_allocate_clear(D_800948F8);
    if (D_800948F4 != NULL) {
        D_800948F0 = resource_allocate_clear(D_800948F8);
        if (D_800948F0 != NULL) {
            return 1;
        }
    }
    return 0;
}
