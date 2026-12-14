#include "room_runtime.h"

s32 enter_room(s32 index) {
    D_800BB0C0 = index;
    if (load_room_blocks(index)) {
        if (populate_room(D_800BB0C0)) {
            return 1;
        }
        release_room_blocks();
    }
    return 0;
}
