#include "common.h"
#include "sdk/hardware.h"

s32 audio_queue_full(void)
{
    u32 status = AI_STATUS;
    if (status & 0x80000000) {
        return 1;
    }
    return 0;
}
