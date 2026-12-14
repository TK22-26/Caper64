#include "episode_save.h"

void release_pickup_bits(void) {
    resource_deallocate(D_800948F0);
    resource_deallocate(D_800948F4);
}
