#include "scheduler.h"

MessageQueue *scheduler_graphics_queue(SceneScheduler *scheduler)
{
    return &scheduler->graphics;
}
