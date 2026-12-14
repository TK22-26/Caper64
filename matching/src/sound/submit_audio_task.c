#include "scheduler.h"
#include "sequence/worker.h"

extern ScheduledTask gAudioTask;

void submit_audio_task(AudioJob *input)
{
    s32 done;

    gAudioTask.task.data = input->commands;
    gAudioTask.task.dataSize = input->bytes;
    gAudioTask.task.code = input->code;
    gAudioTask.task.codeData = input->codeData;

    gAudioTask.next = NULL;
    gAudioTask.reply = &gAudioTaskReplyQueue;
    gAudioTask.message = &done;
    gAudioTask.flags = NEEDS_SP;
    gAudioTask.task.type = TASK_AUDIO;
    gAudioTask.task.boot = gRspBootCode;
    gAudioTask.task.flags = 0;
    gAudioTask.task.bootSize = (u32)gRspBootCodeEnd - (u32)gRspBootCode;
    gAudioTask.task.codeSize = 0x1000;
    gAudioTask.task.codeDataSize = 0x800;
    gAudioTask.task.stack = NULL;
    gAudioTask.task.stackSize = 0;
    gAudioTask.task.output = NULL;
    gAudioTask.task.outputSize = NULL;
    gAudioTask.task.yield = NULL;
    gAudioTask.task.yieldSize = 0;

    send_message(scheduler_audio_queue(&gSceneScheduler), &gAudioTask, BLOCK);
    receive_message(&gAudioTaskReplyQueue, NULL, BLOCK);
}
