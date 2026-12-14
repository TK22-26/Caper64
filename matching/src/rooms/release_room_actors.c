#include "room_runtime.h"

void release_room_actors(void) {
    u32 i;

    if (D_800B2FF0 != NULL) {
        object_release_index(D_800B2FF0);
        D_800B2FF0 = NULL;
    }
    object_destroy_all(D_800C023C);
    object_destroy_all(D_800BBB18);
    object_destroy_all(D_800C026C);
    object_destroy_all(D_800BB038);
    for (i = 0; i < 1; i++) {
        D_800C02C8[i] = NULL;
    }
}
