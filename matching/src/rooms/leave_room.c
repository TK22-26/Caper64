#include "room_runtime.h"

void leave_room(void) {
    if (D_800B9980[D_800BB0C0].voice != NULL) {
        release_sound_source(D_800B9980[D_800BB0C0].voice);
        D_800B9980[D_800BB0C0].voice = NULL;
    }
    release_room_actors();
    release_room_blocks();
    resource_flush_catalog(D_800C0D88);
}
