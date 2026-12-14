#include "room_runtime.h"

s32 enter_room(s32 index) {
    gRoomIndex = index;
    if (load_room_blocks(index)) {
        if (populate_room(gRoomIndex)) {
            return 1;
        }
        release_room_blocks();
    }
    return 0;
}
