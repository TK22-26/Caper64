#include "episode_save.h"

void release_pickup_bits(void) {
    resource_deallocate(gSavedPickupBits);
    resource_deallocate(gCollectedPickupBits);
}
