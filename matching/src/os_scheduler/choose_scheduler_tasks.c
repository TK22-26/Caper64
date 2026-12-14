#include "common.h"
#include "sdk/scheduler.h"

static __inline__ void pop_graphics(Scheduler *scheduler)
{
    scheduler->graphics = scheduler->graphics->next;
    if (!scheduler->graphics) {
        scheduler->graphicsTail = NULL;
    }
}

s32 choose_scheduler_tasks(Scheduler *scheduler, ScheduledTask **sp, ScheduledTask **dp,
                           s32 available)
{
    s32 before = available;
    ScheduledTask *graphics = scheduler->graphics;
    ScheduledTask *audio = scheduler->audio;

    if (scheduler->audioPending && (available & NEEDS_SP)) {
        if (graphics && (graphics->flags & TASK_PARALLEL)) {
            *sp = graphics;
            available &= ~NEEDS_SP;
        } else {
            *sp = audio;
            available &= ~NEEDS_SP;
            scheduler->audioPending = 0;
            scheduler->audio = scheduler->audio->next;
            if (!scheduler->audio) {
                scheduler->audioTail = NULL;
            }
        }
    } else if (ready_frame(graphics)) {
        switch (graphics->flags & TASK_TYPE_MASK) {
        case NEEDS_BOTH:
            if (graphics->state & TASK_YIELDED) {
                if (available & NEEDS_SP) {
                    *sp = graphics;
                    available &= ~NEEDS_SP;
                    if (graphics->state & NEEDS_DP) {
                        *dp = graphics;
                        available &= ~NEEDS_DP;
                    }
                    pop_graphics(scheduler);
                }
            } else if (available == NEEDS_BOTH) {
                *sp = *dp = graphics;
                available = 0;
                pop_graphics(scheduler);
            }
            break;
        case NEEDS_SP:
        case TASK_DRAM | NEEDS_SP:
        case TASK_DRAM | NEEDS_BOTH:
            if (graphics->state & NEEDS_SP) {
                if (available & NEEDS_SP) {
                    *sp = graphics;
                    available &= ~NEEDS_SP;
                }
            } else if ((graphics->state & NEEDS_DP) && (available & NEEDS_DP)) {
                *dp = graphics;
                available &= ~NEEDS_DP;
                pop_graphics(scheduler);
            }
            break;
        case NEEDS_DP:
        case TASK_DRAM:
        case TASK_DRAM | NEEDS_DP:
            break;
        }
    }
    if (available != before) {
        available = choose_scheduler_tasks(scheduler, sp, dp, available);
    }
    return available;
}
