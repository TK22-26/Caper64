#include "common.h"
#include "sdk/pfs.h"
#include "sdk/timers.h"

extern MessageQueue gTransferPakDelayQueue;
extern void *gTransferPakDelayMessages[1];
extern Timer gTransferPakDelayTimer;

s32 transfer_pak_initialize(MessageQueue *queue, Pak *pak, s32 port)
{
    u8 block[PAK_BLOCK_SIZE];
    s32 i;
    s32 result;
    u8 command;

    pak->status = 0;
    command = 0xFE;
    for (i = PAK_BLOCK_SIZE - 1; i >= 0; i--) {
        block[i] = command;
    }
    result = pfs_write_block(queue, port, PAK_BANK_SELECT, block, 0);
    if (result == PAK_CHANGED) {
        result = pfs_write_block(queue, port, PAK_BANK_SELECT, block, 0);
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
    command = 0x84;
    for (i = PAK_BLOCK_SIZE - 1; i >= 0; i--) {
        block[i] = command;
    }
    result = pfs_write_block(queue, port, PAK_BANK_SELECT, block, 0);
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
    if (block[31] != 0x84) {
        return PAK_WRONG_DEVICE;
    }
    result = pfs_status(queue, port);
    if (result) {
        return result;
    }
    create_message_queue(&gTransferPakDelayQueue, gTransferPakDelayMessages, 1);
    schedule_timer(&gTransferPakDelayTimer, 0x895440, 0, &gTransferPakDelayQueue, gTransferPakDelayMessages);
    receive_message(&gTransferPakDelayQueue, NULL, BLOCK);
    pak->status = 0x10;
    pak->bank = 0x84;
    pak->banks = 0xFF;
    pak->queue = queue;
    pak->port = port;
    pak->version = 0xFF;
    pak->entries = 0xFF;
    return 0;
}
