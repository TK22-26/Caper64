#include "common.h"
#include "sdk/pi.h"

s32 pi_submit_request(PiHandle *handle, DeviceMessage *message, s32 direction)
{
    s32 result;

    if (!PI_MANAGER.active) {
        return -1;
    }
    message->handle = handle;
    if (direction == DMA_READ) {
        message->type = DEVICE_HANDLE_READ;
    } else {
        message->type = DEVICE_HANDLE_WRITE;
    }
    if (message->priority == 1) {
        result = jam_message(active_callback_value(), message, NO_BLOCK);
    } else {
        result = send_message(active_callback_value(), message, NO_BLOCK);
    }
    return result;
}
