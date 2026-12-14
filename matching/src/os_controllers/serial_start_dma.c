#include "common.h"
#include "sdk/hardware.h"

#define PIF_RAM 0x1FC007C0

s32 serial_start_dma(s32 direction, void *buffer)
{
    if (SI_STATUS & 3) {
        return -1;
    }
    if (direction == DMA_WRITE) {
        write_back_data_cache(buffer, 64);
    }
    SI_DRAM = guest_physical_address(buffer);
    if (direction == DMA_READ) {
        SI_READ = PIF_RAM;
    } else {
        SI_WRITE = PIF_RAM;
    }
    if (direction == DMA_READ) {
        invalidate_data_cache(buffer, 64);
    }
    return 0;
}
