#include "common.h"
#include "sdk/controllers.h"

s32 set_pad_count(u8 count)
{
    acquire_serial_lock();
    if (count > 4) {
        gPadCount = 4;
    } else {
        gPadCount = count;
    }
    gLastPadCommand = PAD_END;
    release_serial_lock();
    return 0;
}
