#include "common.h"
#include "sdk/video.h"
#include "sdk/timers.h"
#include "sdk/devices.h"

extern u16 gViRetracesRemaining;

void video_manager_loop(void *argument)
{
    DeviceManager *manager;
    DeviceMessage *message = NULL;
    VideoContext *context;
    s32 resetTime = 0;
    u32 previous;

    gViRetracesRemaining = current_vi_context()->retrace;
    if (gViRetracesRemaining == 0) {
        gViRetracesRemaining = 1;
    }
    manager = argument;
    for (;;) {
        receive_message(manager->events, (void **)&message, BLOCK);
        switch (message->type) {
        case VIDEO_RETRACE:
            swap_video_context();
            if (--gViRetracesRemaining == 0) {
                context = current_vi_context();
                if (context->queue) {
                    send_message(context->queue, context->message, NO_BLOCK);
                }
                gViRetracesRemaining = context->retrace;
            }
            gViRetraceCount++;
            if (resetTime) {
                resetTime = 0;
                previous = read_count();
                gSystemTime = previous;
            }
            previous = gLastRetraceCycle;
            gLastRetraceCycle = read_count();
            previous = gLastRetraceCycle - previous;
            gSystemTime += previous;
            break;
        case VIDEO_TIMER:
            service_timer_interrupt();
            break;
        }
    }
}
