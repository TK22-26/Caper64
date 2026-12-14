#include "common.h"
#include "sdk/pi.h"

s32 submit_pi_dma(DeviceMessage *message, s32 priority, s32 direction, u32 device,
                  void *dram, u32 size, MessageQueue *reply)
{
    s32 result;

    if (!PI_MANAGER.active) {
        return -1;
    }
    message->type = direction == DMA_READ ? DEVICE_READ : DEVICE_WRITE;
    message->priority = priority;
    message->reply = reply;
    message->dram = dram;
    message->device = device;
    message->size = size;
    message->handle = NULL;
    if (priority == 1) {
        result = jam_message(active_callback_value(), message, NO_BLOCK);
    } else {
        result = send_message(active_callback_value(), message, NO_BLOCK);
    }
    return result;
}
