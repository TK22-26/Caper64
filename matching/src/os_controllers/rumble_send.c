#include "common.h"
#include "sdk/pak_block.h"

s32 rumble_send(Pak *pak, s32 enabled)
{
    PakBlock *request = (PakBlock *)&gRumbleBuffers[pak->port];
    s32 i;
    s32 result;

    if (!(pak->status & 8)) {
        return PAK_INVALID;
    }
    acquire_serial_lock();
    gRumbleBuffers[pak->port].status = 1;
    request = (PakBlock *)((u8 *)request + pak->port);
    for (i = 0; i < PAK_BLOCK_SIZE; i++) {
        request->data[i] = enabled;
    }
    gLastPadCommand = PAD_END;
    serial_start_dma(DMA_WRITE, &gRumbleBuffers[pak->port]);
    receive_message(pak->queue, NULL, BLOCK);
    serial_start_dma(DMA_READ, &gRumbleBuffers[pak->port]);
    receive_message(pak->queue, NULL, BLOCK);
    result = request->rx & 0xC0;
    if (!result) {
        if (!enabled) {
            if (request->crc != 0) {
                result = PAK_TRANSFER_ERROR;
            }
        } else if (request->crc != 0xEB) {
            result = PAK_TRANSFER_ERROR;
        }
    }
    release_serial_lock();
    return result;
}
