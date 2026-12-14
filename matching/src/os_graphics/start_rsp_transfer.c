#include "common.h"
#include "sdk/hardware.h"

s32 start_rsp_transfer(s32 direction, u32 sp, void *dram, u32 size)
{
    if (rsp_transfer_busy()) {
        return -1;
    }
    SP_MEMORY = sp;
    SP_DRAM = guest_physical_address(dram);
    if (direction == DMA_READ) {
        SP_WRITE = size - 1;
    } else {
        SP_READ = size - 1;
    }
    return 0;
}
