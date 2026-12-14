#include "common.h"
#include "sdk/scheduler.h"

MessageQueue *scheduler_command_queue(Scheduler *scheduler)
{
    return &scheduler->commands;
}
