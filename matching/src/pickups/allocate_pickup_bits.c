#include "episode_save.h"

s32 allocate_pickup_bits(u32 count) {
    gPickupBitsetBytes = (count + 7) >> 3;
    gCollectedPickupBits = resource_allocate_clear(gPickupBitsetBytes);
    if (gCollectedPickupBits != NULL) {
        gSavedPickupBits = resource_allocate_clear(gPickupBitsetBytes);
        if (gSavedPickupBits != NULL) {
            return 1;
        }
    }
    return 0;
}
