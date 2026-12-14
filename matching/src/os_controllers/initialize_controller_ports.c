#include "common.h"
#include "sdk/controllers.h"
#include "sdk/timers.h"

extern s32 gControllerPortsInitialized;
extern MessageQueue gControllerInitQueue;
extern void *gControllerInitMessages[1];

#define PAD_STARTUP_DELAY 0x165A0BC

s32 initialize_controller_ports(MessageQueue *queue, u8 *connected, PadStatus *status)
{
    Timer timer;
    MessageQueue waitQueue;
    void *message;
    u64 now;
    s32 result;

    if (gControllerPortsInitialized) {
        return 0;
    }
    gControllerPortsInitialized = 1;
    now = read_system_time();
    if (now < PAD_STARTUP_DELAY) {
        create_message_queue(&waitQueue, &message, 1);
        schedule_timer(&timer, PAD_STARTUP_DELAY - now, 0, &waitQueue, &message);
        receive_message(&waitQueue, &message, BLOCK);
    }
    gPadCount = 4;
    build_pad_query(PAD_QUERY);
    serial_start_dma(DMA_WRITE, &gPadCommandBuffer);
    receive_message(queue, &message, BLOCK);
    result = serial_start_dma(DMA_READ, &gPadCommandBuffer);
    receive_message(queue, &message, BLOCK);
    parse_pad_status(connected, status);
    gLastPadCommand = PAD_QUERY;
    create_serial_lock();
    create_message_queue(&gControllerInitQueue, gControllerInitMessages, 1);
    return result;
}
