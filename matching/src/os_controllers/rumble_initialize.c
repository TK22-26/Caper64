#include "common.h"
#include "sdk/pak_block.h"

static __inline__ void prepare_rumble(s32 port)
{
    u8 *data = (u8 *)&gRumbleBuffers[port];
    PakBlock request;
    s32 i;

    request.dummy = PAD_NOP;
    request.tx = 35;
    request.rx = 1;
    request.command = PAD_WRITE_BLOCK;
    request.addressHigh = 0xC0;
    request.addressLow = pak_address_crc(0x600);
    if (port) {
        for (i = 0; i < port; i++) {
            *data++ = 0;
        }
    }
    *PAK_REQUEST(data) = request;
    data[sizeof(request)] = PAD_END;
}

s32 rumble_initialize(MessageQueue *queue, Pak *pak, s32 port)
{
    u8 block[PAK_BLOCK_SIZE];
    s32 result;

    pak->queue = queue;
    pak->port = port;
    pak->bank = 0xFF;
    pak->status = 0;
    result = pfs_select_bank(pak, 0xFE);
    if (result == PAK_CHANGED) {
        result = pfs_select_bank(pak, 0x80);
    }
    if (result) {
        return result;
    }
    result = pfs_read_block(queue, port, PAK_BANK_SELECT, block);
    if (result == PAK_CHANGED) {
        result = PAK_TRANSFER_ERROR;
    }
    if (result) {
        return result;
    }
    if (block[31] == 0xFE) {
        return PAK_WRONG_DEVICE;
    }
    result = pfs_select_bank(pak, 0x80);
    if (result == PAK_CHANGED) {
        result = PAK_TRANSFER_ERROR;
    }
    if (result) {
        return result;
    }
    result = pfs_read_block(queue, port, PAK_BANK_SELECT, block);
    if (result == PAK_CHANGED) {
        result = PAK_TRANSFER_ERROR;
    }
    if (result) {
        return result;
    }
    if (block[31] != 0x80) {
        return PAK_WRONG_DEVICE;
    }
    if (!(pak->status & 8)) {
        prepare_rumble(port);
    }
    pak->status = 8;
    return 0;
}
