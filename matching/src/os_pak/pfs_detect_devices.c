#include "common.h"
#include "sdk/pfs.h"

s32 pfs_detect_devices(MessageQueue *queue, u8 *present)
{
    PadStatus status[4];
    void *message;
    u8 connected;
    u8 mask = 0;
    s32 attempts = 3;
    s32 i;
    s32 result;

    acquire_serial_lock();
    do {
        prepare_controller_query(PAD_QUERY);
        serial_start_dma(DMA_WRITE, &gPakCommandBuffer);
        receive_message(queue, &message, BLOCK);
        result = serial_start_dma(DMA_READ, &gPakCommandBuffer);
        receive_message(queue, &message, BLOCK);
        parse_controller_reply(&connected, status);
        for (i = 0; i < gPadCount; i++) {
            if (!(status[i].status & 4)) {
                attempts--;
                break;
            }
        }
        if (i == gPadCount) {
            attempts = 0;
        }
    } while (attempts > 0);
    for (i = 0; i < gPadCount; i++) {
        if (!status[i].error && (status[i].status & 1)) {
            mask |= 1 << i;
        }
    }
    release_serial_lock();
    *present = mask;
    return result;
}
