#include "room_runtime.h"

void release_room_blocks(void) {
    if (D_800BB010 != NULL) {
        resource_deallocate(D_800BB010);
        D_800BB010 = NULL;
    }
    if (D_800B2F70 != NULL) {
        resource_deallocate(D_800B2F70);
        D_800B2F70 = NULL;
    }
}
