#include "common.h"
#include "sdk/video.h"

void vi_schedule_retrace(MessageQueue *queue, void *message, u32 count)
{
    u32 mask = disable_interrupts();
    gPendingVideo->queue = queue;
    gPendingVideo->message = message;
    gPendingVideo->retrace = count;
    restore_interrupts(mask);
}
