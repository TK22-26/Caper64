#include "common.h"
#include "sdk/pi.h"

extern MessageQueue D_800956B0;

void resource_rom_transfer(u32 offset, void *dest, u32 size)
{
    DeviceMessage transfer;
    void *reply;
    u32 address = offset;
    u8 *buffer = dest;

    while (size != 0) {
        u32 chunk = size;
        if (chunk > 0x2000) {
            chunk = 0x2000;
        }
        invalidate_data_cache(buffer, chunk);
        submit_pi_dma(&transfer, 0, DMA_READ, address, buffer, chunk, &D_800956B0);
        receive_message(&D_800956B0, &reply, BLOCK);
        address += chunk;
        buffer += chunk;
        size -= chunk;
    }
}
