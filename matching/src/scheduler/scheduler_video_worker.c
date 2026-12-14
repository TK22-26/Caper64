#include "common.h"
#include "scheduler.h"

void scheduler_video_worker(void *argument)
{
    SceneScheduler *scheduler = argument;
    void *event = NULL;

    for (;;) {
        receive_message(&scheduler->video, &event, BLOCK);
        switch ((u32)event) {
        case SCHED_RETRACE:
            scheduler_notify_clients(scheduler, &scheduler->retraceMessage);
            if (scheduler->resetState != SCENE_RUNNING) {
                if (scheduler->resetCountdown) {
                    scheduler->resetCountdown--;
                } else if (scheduler->resetState == SCENE_RESET_WAIT && reset_rsp_pc() == 0) {
                    scheduler->resetState = SCENE_RESET_STOP;
                    vi_set_vertical_scale(1.0f);
                    set_video_blackout(1);
                }
            }
            break;
        case SCHED_RESET:
#if REVISION == 11
            if (gVideoStandard == VIDEO_PAL) {
                scheduler->resetCountdown = 25 / scheduler->retraces - 3;
            } else {
                scheduler->resetCountdown = 30 / scheduler->retraces - 3;
            }
#else
            scheduler->resetCountdown = 5;
#endif
            scheduler->resetState = SCENE_RESET_WAIT;
            scheduler_notify_clients(scheduler, &scheduler->resetMessage);
            break;
        }
    }
}
