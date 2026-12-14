#include "common.h"
#include "sdk/pi_timing.h"

s32 pi_start_dma(PiHandle *handle, s32 direction, u32 device, void *dram, u32 size)
{
    sync_pi_timing(handle);
    PI_DRAM = guest_physical_address(dram);
    PI_CART = (handle->base | device) & 0x1FFFFFFF;
    switch (direction) {
    case DMA_READ:
        PI_WRITE = size - 1;
        break;
    case DMA_WRITE:
        PI_READ = size - 1;
        break;
    default:
        return -1;
    }
    return 0;
}
