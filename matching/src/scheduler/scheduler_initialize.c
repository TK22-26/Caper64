#include "common.h"
#include "scheduler.h"

/* The worker stacks grow down from these boundaries. */
extern void *gActiveMesh;
extern u8 gDialogueAlpha;
extern void *gTransferPakDelayMessages[1];

void scheduler_initialize(SceneScheduler *scheduler, VideoMode *mode, u8 retraces)
{
    scheduler->reset = 1;
    scheduler->runningGraphics = NULL;
    scheduler->runningAudio = NULL;
    scheduler->waitingGraphics = NULL;
    scheduler->clients = NULL;
    scheduler->retraceMessage = SCENE_RETRACE;
    scheduler->resetMessage = SCENE_RESET;
    scheduler->retraces = retraces;
    scheduler->resetState = SCENE_RUNNING;

    create_message_queue(&scheduler->video, scheduler->videoBuffer, 8);
    create_message_queue(&scheduler->sp, scheduler->spBuffer, 8);
    create_message_queue(&scheduler->dp, scheduler->dpBuffer, 8);
    create_message_queue(&scheduler->graphics, scheduler->graphicsBuffer, 8);
    create_message_queue(&scheduler->audio, scheduler->audioBuffer, 8);
    create_message_queue(&scheduler->ready, scheduler->readyBuffer, 8);

    create_video_manager(254);
    vi_select_mode(mode);
    set_video_blackout(1);
    vi_schedule_retrace(&scheduler->video, (void *)SCHED_RETRACE, retraces);
    register_event(4, &scheduler->sp, (void *)SCHED_SP);
    register_event(9, &scheduler->dp, (void *)SCHED_DP);
    register_event(14, &scheduler->video, (void *)SCHED_RESET);

    initialize_thread(&scheduler->videoThread, 19, scheduler_video_worker,
                      scheduler, &gActiveMesh, 120);
    start_thread(&scheduler->videoThread);
    initialize_thread(&scheduler->audioThread, 18, scheduler_audio_worker,
                      scheduler, &gDialogueAlpha, 110);
    start_thread(&scheduler->audioThread);
    initialize_thread(&scheduler->graphicsThread, 17, scheduler_graphics_worker,
                      scheduler, gTransferPakDelayMessages, 100);
    start_thread(&scheduler->graphicsThread);
}
