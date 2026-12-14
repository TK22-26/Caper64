#include "room_motion.h"
#include "room_runtime.h"

s32 load_room_blocks(s32 index) {
    gRoomMesh = LOAD_ROOM_BLOCK(gEpisodeRooms[gEpisodeIndex].meshes[index]);
    if (gRoomMesh != NULL) {
        gRoomSetup = LOAD_ROOM_BLOCK(gEpisodeRooms[gEpisodeIndex].scripts[index]);
        if (gRoomSetup != NULL) {
            return 1;
        }
        resource_deallocate(gRoomMesh);
    }
    return 0;
}
