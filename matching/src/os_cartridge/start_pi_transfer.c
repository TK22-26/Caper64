#include "common.h"
#include "sdk/hardware.h"

s32 start_pi_transfer(s32 direction, u32 device, void *dram, u32 size)
{
    while (PI_STATUS & 3) {
    }
    PI_DRAM = guest_physical_address(dram);
    PI_CART = (gRomBase | device) & 0x1FFFFFFF;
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
