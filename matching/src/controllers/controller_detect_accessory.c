#include "common.h"
#include "scheduler.h"
#include "sdk/pfs.h"

extern PadStatus D_80095740[4];

enum { PAD_MISSING, PAD_UNKNOWN, PAD_STANDARD, PAD_RUMBLE, PAD_TRANSFER };

s32 controller_detect_accessory(s32 port, s32 skipPak)
{
    Pak pak;
    s32 type = PAD_MISSING;

    controller_lock_serial();
    request_pad_query(&D_800956E8);
    receive_message(&D_800956E8, NULL, BLOCK);
    read_pad_status(D_80095740);
    if (!(D_80095740[port].error & 8) && (D_80095740[port].type & 0x1F07) == 5) {
        type = PAD_STANDARD;
        if (!skipPak && pfs_initialize(&D_800956E8, &pak, port) == PAK_WRONG_DEVICE) {
            type = PAD_UNKNOWN;
            if (rumble_initialize(&D_800956E8, &pak, port) == 0) {
                type = PAD_RUMBLE;
            } else if (transfer_pak_initialize(&D_800956E8, &pak, port) == 0) {
                type = PAD_TRANSFER;
            }
        }
    }
    controller_unlock_serial();
    return type;
}
