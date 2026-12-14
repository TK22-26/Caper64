#include "common.h"
#include "sdk/video.h"
#include "sdk/timers.h"
#include "sdk/devices.h"

extern u16 D_800B1B20;

void video_manager_loop(void *argument)
{
    DeviceManager *manager;
    DeviceMessage *message = NULL;
    VideoContext *context;
    s32 resetTime = 0;
    u32 previous;

    D_800B1B20 = current_vi_context()->retrace;
    if (D_800B1B20 == 0) {
        D_800B1B20 = 1;
    }
    manager = argument;
    for (;;) {
        receive_message(manager->events, (void **)&message, BLOCK);
        switch (message->type) {
        case VIDEO_RETRACE:
            swap_video_context();
            if (--D_800B1B20 == 0) {
                context = current_vi_context();
                if (context->queue) {
                    send_message(context->queue, context->message, NO_BLOCK);
                }
                D_800B1B20 = context->retrace;
            }
            RETRACE_COUNT++;
            if (resetTime) {
                resetTime = 0;
                previous = read_count();
                SYSTEM_TIME = previous;
            }
            previous = LAST_RETRACE;
            LAST_RETRACE = read_count();
            previous = LAST_RETRACE - previous;
            SYSTEM_TIME += previous;
            break;
        case VIDEO_TIMER:
            service_timer_interrupt();
            break;
        }
    }
}
