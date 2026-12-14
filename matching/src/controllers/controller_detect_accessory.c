#include "common.h"
#include "scheduler.h"
#include "sdk/pfs.h"
#include "game_controller.h"

extern PadStatus gControllerStatus[4];

enum { PAD_MISSING, PAD_UNKNOWN, PAD_STANDARD, PAD_RUMBLE, PAD_TRANSFER };

s32 controller_detect_accessory(s32 port, s32 skipPak)
{
    Pak pak;
    s32 type = PAD_MISSING;

    controller_lock_serial();
    request_pad_query(&gControllerSerialQueue);
    receive_message(&gControllerSerialQueue, NULL, BLOCK);
    read_pad_status(gControllerStatus);
    if (!(gControllerStatus[port].error & 8) && (gControllerStatus[port].type & 0x1F07) == 5) {
        type = PAD_STANDARD;
        if (!skipPak && pfs_initialize(&gControllerSerialQueue, &pak, port) == PAK_WRONG_DEVICE) {
            type = PAD_UNKNOWN;
            if (rumble_initialize(&gControllerSerialQueue, &pak, port) == 0) {
                type = PAD_RUMBLE;
            } else if (transfer_pak_initialize(&gControllerSerialQueue, &pak, port) == 0) {
                type = PAD_TRANSFER;
            }
        }
    }
    controller_unlock_serial();
    return type;
}
