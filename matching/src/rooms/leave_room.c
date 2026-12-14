#include "room_runtime.h"

void leave_room(void) {
    if (gRoomScriptStates[gRoomIndex].voice != NULL) {
        release_sound_source(gRoomScriptStates[gRoomIndex].voice);
        gRoomScriptStates[gRoomIndex].voice = NULL;
    }
    release_room_actors();
    release_room_blocks();
    resource_flush_catalog(gResourceCatalog);
}
