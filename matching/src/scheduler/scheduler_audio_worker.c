#include "common.h"
#include "scheduler.h"

enum { GRAPHICS_IDLE, GRAPHICS_YIELDED, GRAPHICS_FINISHED };

void scheduler_audio_worker(void *argument)
{
    SceneScheduler *scheduler = argument;
    ScheduledTask *task;
    void *event = NULL;
    ScheduledTask *graphics;
    s32 state;

    task = NULL;
    for (;;) {
        receive_message(&scheduler->audio, (void **)&task, BLOCK);
#if REVISION == 11
        if (scheduler->resetState != SCENE_RESET_STOP) {
#else
        if (scheduler->resetState != SCENE_RESET_WAIT) {
#endif
            state = GRAPHICS_IDLE;
            write_back_all_data_cache();
            graphics = scheduler->runningGraphics;
            if (graphics) {
                state = GRAPHICS_FINISHED;
                request_task_yield();
                receive_message(&scheduler->sp, &event, BLOCK);
                if (task_yielded(&graphics->task)) {
                    state = GRAPHICS_YIELDED;
                }
            }
            scheduler->runningAudio = task;
            prepare_signal_task(&task->task);
            resume_signal_processor(&task->task);
            receive_message(&scheduler->sp, &event, BLOCK);
            scheduler->runningAudio = NULL;

            if (state == GRAPHICS_IDLE) {
                if (scheduler->waitingGraphics) {
                    send_message(&scheduler->ready, &event, BLOCK);
                }
            } else if (state == GRAPHICS_YIELDED) {
                prepare_signal_task(&graphics->task);
                resume_signal_processor(&graphics->task);
            } else if (state == GRAPHICS_FINISHED) {
                /* Forward the completion consumed while waiting for a yield. */
                send_message(&scheduler->sp, &event, BLOCK);
            }
        }
        send_message(task->reply, task->message, BLOCK);
    }
}
