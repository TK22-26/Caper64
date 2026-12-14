#include "common.h"
#include "sdk/pi_timing.h"

s32 pi_handle_read_word(PiHandle *handle, u32 device, u32 *word)
{
    sync_pi_timing(handle);
    *word = *(volatile u32 *)(handle->base | device | 0xA0000000);
    return 0;
}
