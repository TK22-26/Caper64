#include "common.h"
#include "sdk/pfs.h"

s32 pfs_status(MessageQueue *queue, s32 port)
{
    PadStatus status;
    void *message;
    s32 result;

    gInodeCacheBank = 0xFA;
    pfs_pack_status(port, PAD_QUERY);
    serial_start_dma(DMA_WRITE, &gPakCommandBuffer);
    receive_message(queue, &message, BLOCK);
    result = serial_start_dma(DMA_READ, &gPakCommandBuffer);
    receive_message(queue, &message, BLOCK);
    pfs_unpack_status(port, &status);
    if ((status.status & 1) && (status.status & 2)) {
        return PAK_CHANGED;
    }
    if (status.error || !(status.status & 1)) {
        return PAK_MISSING;
    }
    if (status.status & 4) {
        return PAK_TRANSFER_ERROR;
    }
    return result;
}
