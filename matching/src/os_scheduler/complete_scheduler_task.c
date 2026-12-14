#include "common.h"
#include "sdk/scheduler.h"

extern s32 gUnblankOnFrameSwap;

s32 complete_scheduler_task(Scheduler *scheduler, ScheduledTask *task)
{
    if (task->state & NEEDS_BOTH) {
        return 0;
    }
    send_message(task->reply, task->message, BLOCK);
    if (task->task.type == TASK_GRAPHICS &&
        (task->flags & (TASK_LAST | TASK_SWAP)) == (TASK_LAST | TASK_SWAP)) {
        if (gUnblankOnFrameSwap) {
            set_video_blackout(0);
            gUnblankOnFrameSwap = 0;
        }
        vi_queue_framebuffer(task->framebuffer);
    }
    return 1;
}
