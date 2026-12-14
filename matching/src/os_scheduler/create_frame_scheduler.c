#include "common.h"
#include "sdk/scheduler.h"

extern VideoMode gVideoModes[];

void create_frame_scheduler(Scheduler *scheduler, void *stack, s32 priority, u8 mode,
                            u8 retraces)
{
    scheduler->sp = NULL;
    scheduler->dp = NULL;
    scheduler->clients = NULL;
    scheduler->frames = 0;
    scheduler->audio = NULL;
    scheduler->graphics = NULL;
    scheduler->audioTail = NULL;
    scheduler->graphicsTail = NULL;
    scheduler->retrace.type = 1;
    scheduler->reset.type = 4;

    create_message_queue(&scheduler->events, scheduler->eventBuffer, 8);
    create_message_queue(&scheduler->commands, scheduler->commandBuffer, 8);
    create_video_manager(254);
    vi_select_mode(&gVideoModes[mode]);
    set_video_blackout(1);
    register_event(4, &scheduler->events, (void *)SCHED_SP);
    register_event(9, &scheduler->events, (void *)SCHED_DP);
    register_event(14, &scheduler->events, (void *)SCHED_RESET);
    vi_schedule_retrace(&scheduler->events, (void *)SCHED_RETRACE, retraces);
    initialize_thread(&scheduler->thread, 4, scheduler_event_loop, scheduler, stack, priority);
    start_thread(&scheduler->thread);
}
