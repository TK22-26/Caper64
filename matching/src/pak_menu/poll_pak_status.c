#include "room_pak.h"

s32 poll_pak_status(void)
{
    s32 status;
    s32 available;

    controller_lock_serial();
    status = pfs_free_bytes(D_80094E30, &available);
    if (status == PAK_NEW) {
        status = pfs_initialize(controller_serial_queue(), D_80094E30, 0);
    }
    controller_unlock_serial();

    if (!controller_detect_accessory(0, 1)) {
        status = D_80086ED4;
    } else {
        D_80086ED4 = status;
    }
    return status;
}
