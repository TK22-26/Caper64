#include "room_motion.h"
#include "room_runtime.h"

void release_room_blocks(void) {
    if (gRoomSetup != NULL) {
        resource_deallocate(gRoomSetup);
        gRoomSetup = NULL;
    }
    if (gRoomMesh != NULL) {
        resource_deallocate(gRoomMesh);
        gRoomMesh = NULL;
    }
}
