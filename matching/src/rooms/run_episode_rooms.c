#include "room_runtime.h"

s32 run_episode_rooms(void) {
    s32 failed = 0;
    s32 entered = 1;
    s32 room;

    while (!failed && !D_800BBB0C) {
        room = find_room_index(D_800C0DD8);
        if (room != -1) {
            D_800BB014 = 0;
            D_800BFDA8 = 0;
            D_800BB9E8 = 0;
            entered = enter_room(room);
            if (entered) {
                if (D_800BB4C8 && !start_named_cutscene(D_800BFB20)) {
                    D_800BB4C8 = 0;
                    D_800BB9E8 = 0;
                    D_800BB0B4 = 0;
                    D_800BFB88 = 1;
                    D_800BBB0C = 1;
                    D_800BB0E8 = 1;
                    D_800BFDA8 = 1;
                }
                run_room_loop();
                leave_room();
                if (!D_800BBB0C && D_800BB9E8) {
                    restore_episode_checkpoint();
                    D_800BB9E8 = 0;
                }
            } else {
                failed = 1;
            }
        } else {
            entered = 0;
            failed = 1;
        }
    }
    return entered;
}
