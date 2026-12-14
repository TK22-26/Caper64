#include "scheduler.h"

void scheduler_request_reset(SceneScheduler *scheduler)
{
    scheduler->reset = 1;
}
