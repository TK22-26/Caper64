#include "scheduler.h"

MessageQueue *scheduler_audio_queue(SceneScheduler *scheduler)
{
    return &scheduler->audio;
}
