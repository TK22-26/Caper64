#include "common.h"
#include "sdk/scheduler.h"

ScheduledTask *scheduler_ready_frame(ScheduledTask *task)
{
    return ready_frame(task);
}
