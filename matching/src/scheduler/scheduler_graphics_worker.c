#include "common.h"
#include "scheduler.h"

void scheduler_graphics_worker(void *argument)
{
    SceneScheduler *scheduler = argument;
    ScheduledTask *task;
    void *event = NULL;
    u32 mask;

    for (;;) {
        receive_message(&scheduler->graphics, (void **)&task, BLOCK);
#if REVISION == 11
        if (scheduler->resetState == SCENE_RUNNING) {
#else
        if (scheduler->resetState != SCENE_RESET_WAIT) {
#endif
            scheduler_wait_framebuffer(scheduler, task);
            mask = change_interrupt_mask(1);
            if (scheduler->runningAudio) {
                scheduler->waitingGraphics = task;
                change_interrupt_mask(mask);
                receive_message(&scheduler->ready, &event, BLOCK);
                mask = change_interrupt_mask(1);
                scheduler->waitingGraphics = NULL;
            }
            change_interrupt_mask(mask);

            mask = change_interrupt_mask(1);
            scheduler->runningGraphics = task;
            change_interrupt_mask(mask);
            prepare_signal_task(&task->task);
            resume_signal_processor(&task->task);
            receive_message(&scheduler->sp, &event, BLOCK);
            mask = change_interrupt_mask(1);
            scheduler->runningGraphics = NULL;
            change_interrupt_mask(mask);
            receive_message(&scheduler->dp, &event, BLOCK);
            if (task->flags & TASK_SWAP) {
                if (scheduler->reset) {
                    set_video_blackout(0);
                    scheduler->reset = 0;
                }
                vi_queue_framebuffer(task->framebuffer);
            }
        }
        send_message(task->reply, task->message, BLOCK);
    }
}
