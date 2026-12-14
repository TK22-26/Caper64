#include "common.h"
#include "sdk/controllers.h"

s32 request_pad_query(MessageQueue *queue)
{
    s32 result;

    acquire_serial_lock();
    if (PAD_COMMAND != PAD_QUERY) {
        build_pad_query(PAD_QUERY);
        serial_start_dma(DMA_WRITE, &PAD_BUFFER);
        receive_message(queue, NULL, BLOCK);
    }
    result = serial_start_dma(DMA_READ, &PAD_BUFFER);
    PAD_COMMAND = PAD_QUERY;
    release_serial_lock();
    return result;
}
