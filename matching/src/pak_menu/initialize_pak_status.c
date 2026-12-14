#include "room_pak.h"

s32 initialize_pak_status(void)
{
    s32 status;

    controller_lock_serial();
    status = pfs_initialize(controller_serial_queue(), gMenuPak, 0);
    if (status == PAK_RETRY) {
        status = pfs_initialize(controller_serial_queue(), gMenuPak, 0);
    }
    controller_unlock_serial();

    if (!controller_detect_accessory(0, 1)) {
        status = gCachedPakStatus;
    } else {
        gCachedPakStatus = status;
    }
    return status;
}
