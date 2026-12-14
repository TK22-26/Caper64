#include "common.h"
#include "sdk/scheduler.h"

extern SignalTask D_800B1AD0;
void copy_memory_blocks(const void *src, void *dst, s32 count);

#define RSP_TASK D_800B1AD0

void prepare_signal_task(SignalTask *task)
{
    SignalTask *copy = &RSP_TASK;

    copy_memory_blocks(task, copy, sizeof(*copy));
    if (copy->code) {
        copy->code = (void *)guest_physical_address(copy->code);
    }
    if (copy->codeData) {
        copy->codeData = (void *)guest_physical_address(copy->codeData);
    }
    if (copy->stack) {
        copy->stack = (void *)guest_physical_address(copy->stack);
    }
    if (copy->output) {
        copy->output = (void *)guest_physical_address(copy->output);
    }
    if (copy->outputSize) {
        copy->outputSize = (u64 *)guest_physical_address(copy->outputSize);
    }
    if (copy->data) {
        copy->data = (void *)guest_physical_address(copy->data);
    }
    if (copy->yield) {
        copy->yield = (void *)guest_physical_address(copy->yield);
    }
    if (copy->flags & 1) {
        copy->codeData = copy->yield;
        copy->codeDataSize = copy->yieldSize;
        task->flags &= ~1;
        if (copy->flags & 4) {
            copy->code = *(void **)(((u32)task->yield + 0xBFC) | 0xA0000000);
        }
    }

    write_back_data_cache(copy, sizeof(*copy));
    write_rsp_status(0x2B00);
    while (set_rsp_pc(0x04001000) == -1) {
    }
    while (start_rsp_transfer(DMA_WRITE, 0x04000FC0, copy, sizeof(*copy)) == -1) {
    }
    while (rsp_transfer_busy()) {
    }
    while (start_rsp_transfer(DMA_WRITE, 0x04001000, copy->boot, copy->bootSize) == -1) {
    }
}
