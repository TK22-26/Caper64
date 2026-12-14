#include "room_pak.h"

s32 poll_pak_status(void)
{
    s32 status;
    s32 available;

    controller_lock_serial();
    status = pfs_free_bytes(gMenuPak, &available);
    if (status == PAK_NEW) {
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
