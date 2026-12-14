#include "scheduler.h"
#include "sequence/worker.h"

extern ScheduledTask D_800BB700;

void submit_audio_task(AudioJob *input)
{
    s32 done;

    D_800BB700.task.data = input->commands;
    D_800BB700.task.dataSize = input->bytes;
    D_800BB700.task.code = input->code;
    D_800BB700.task.codeData = input->codeData;

    D_800BB700.next = NULL;
    D_800BB700.reply = &D_80094808;
    D_800BB700.message = &done;
    D_800BB700.flags = NEEDS_SP;
    D_800BB700.task.type = TASK_AUDIO;
    D_800BB700.task.boot = D_80080040;
    D_800BB700.task.flags = 0;
    D_800BB700.task.bootSize = (u32)D_80080110 - (u32)D_80080040;
    D_800BB700.task.codeSize = 0x1000;
    D_800BB700.task.codeDataSize = 0x800;
    D_800BB700.task.stack = NULL;
    D_800BB700.task.stackSize = 0;
    D_800BB700.task.output = NULL;
    D_800BB700.task.outputSize = NULL;
    D_800BB700.task.yield = NULL;
    D_800BB700.task.yieldSize = 0;

    send_message(scheduler_audio_queue(&D_800C0E20), &D_800BB700, BLOCK);
    receive_message(&D_80094808, NULL, BLOCK);
}
