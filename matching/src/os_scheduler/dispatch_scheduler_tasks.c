#include "common.h"
#include "sdk/scheduler.h"

extern s32 D_800909B4;
extern s32 D_800909B8;

void dispatch_scheduler_tasks(Scheduler *scheduler, ScheduledTask *sp, ScheduledTask *dp)
{
    if (sp) {
        if (sp->task.type == TASK_AUDIO) {
            write_back_all_data_cache();
        }
        sp->state &= ~(TASK_YIELD | TASK_YIELDED);
        prepare_signal_task(&sp->task);
        resume_signal_processor(&sp->task);
        scheduler->sp = sp;
        if (sp == dp) {
            scheduler->dp = dp;
        }
    }
    if (dp && dp != sp) {
        submit_display_list(dp->task.output, *dp->task.outputSize);
        D_800909B4 = 1;
        D_800909B8 = 0;
        scheduler->dp = dp;
    }
}
