#include "common.h"
#include "sdk/controllers.h"

s32 request_pad_query(MessageQueue *queue)
{
    s32 result;

    acquire_serial_lock();
    if (gLastPadCommand != PAD_QUERY) {
        build_pad_query(PAD_QUERY);
        serial_start_dma(DMA_WRITE, &gPadCommandBuffer);
        receive_message(queue, NULL, BLOCK);
    }
    result = serial_start_dma(DMA_READ, &gPadCommandBuffer);
    gLastPadCommand = PAD_QUERY;
    release_serial_lock();
    return result;
}
