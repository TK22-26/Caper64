#include "common.h"
#include "sdk/hardware.h"

extern u8 gAiNeedsAddressAdjustment;

s32 queue_ai_buffer(u8 *buffer, u32 size)
{
    u8 *address;

    if (audio_queue_full()) {
        return -1;
    }

    /* Compensate when the previous DMA ended on an 8 KiB boundary. */
    address = buffer;
    if (gAiNeedsAddressAdjustment) {
        address -= 0x2000;
    }
    if (((u32)(buffer + size) & 0x1FFF) == 0) {
        gAiNeedsAddressAdjustment = 1;
    } else {
        gAiNeedsAddressAdjustment = 0;
    }
    AI_ADDRESS = guest_physical_address(address);
    AI_LENGTH = size;
    return 0;
}
