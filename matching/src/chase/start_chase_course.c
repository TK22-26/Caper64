#include "riders.h"

extern RoomTextDirectory *D_800C06BC;

s32 start_chase_course(RoomActor *actor, s32 mode) {
    s32 started = 0;

    (void)actor;
    D_80095560 = (mode & 0x7F) == 0 ? &D_80089C30 : &D_80089D58;
    D_800B594C = 0;
    D_80095564 = resolve_text_key(D_800C06BC, D_80095560->path);
    if (D_80095564 && configure_chase_camera()) {
        D_80095664 = spawn_rider();
        if (D_80095664) {
            D_80095668 = NULL;
            if (!(mode & 0x80)) {
                D_80095668 = spawn_pursuer();
            }
            D_800BB014 = 4;
            started = 1;
        }
    }
    return started;
}
