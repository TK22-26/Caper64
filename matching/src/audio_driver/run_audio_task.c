#include "sequence/worker.h"

/* The reply starts 0x68 bytes above the task in the worker frame. */
typedef struct {
    ScheduledTask work;
    u8 reserved58[0x10];
} AudioTask;

void run_audio_task(AudioJob *job)
{
    AudioTask audio;
    SchedulerMessage done;

    audio.work.next = NULL;
    audio.work.message = &done;
    audio.work.reply = &gAudioWorkerQueues->replies;
    audio.work.flags = NEEDS_SP;
    audio.work.task.data = job->commands;
    audio.work.task.dataSize = job->bytes;
    audio.work.task.type = TASK_AUDIO;
    audio.work.task.boot = gRspBootCode;
    audio.work.task.bootSize = gRspBootCodeEnd - gRspBootCode;
    audio.work.task.flags = 0;
    audio.work.task.code = job->code;
    audio.work.task.codeData = job->codeData;
    audio.work.task.codeSize = 0x1000;
    audio.work.task.codeDataSize = 0x800;
    audio.work.task.stack = NULL;
    audio.work.task.stackSize = 0;
    audio.work.task.output = NULL;
    audio.work.task.outputSize = NULL;
    audio.work.task.yield = NULL;
    audio.work.task.yieldSize = 0;

    send_message(scheduler_command_queue(gAudioWorkerScheduler), &audio, BLOCK);
    receive_message(&gAudioWorkerQueues->replies, NULL, BLOCK);
}
