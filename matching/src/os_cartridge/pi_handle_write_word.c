#include "common.h"
#include "sdk/pi_timing.h"

s32 pi_handle_write_word(PiHandle *handle, u32 device, u32 word)
{
    sync_pi_timing(handle);
    *(volatile u32 *)(handle->base | device | 0xA0000000) = word;
    return 0;
}
