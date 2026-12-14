#include "common.h"
#include "sdk/controllers.h"

s32 request_pad_read(MessageQueue *queue)
{
    s32 result;

    acquire_serial_lock();
    if (gLastPadCommand != PAD_READ) {
        build_pad_read();
        serial_start_dma(DMA_WRITE, &gPadCommandBuffer);
        receive_message(queue, NULL, BLOCK);
    }
    result = serial_start_dma(DMA_READ, &gPadCommandBuffer);
    gLastPadCommand = PAD_READ;
    release_serial_lock();
    return result;
}
