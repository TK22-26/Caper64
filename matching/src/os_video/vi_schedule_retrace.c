#include "common.h"
#include "sdk/video.h"

void vi_schedule_retrace(MessageQueue *queue, void *message, u32 count)
{
    u32 mask = disable_interrupts();
    PENDING_VIDEO->queue = queue;
    PENDING_VIDEO->message = message;
    PENDING_VIDEO->retrace = count;
    restore_interrupts(mask);
}
