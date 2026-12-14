#include "common.h"

extern u8 D_800BB018;
extern u8 D_800BBA14;

void acquire_serial_lock(void);
void release_serial_lock(void);

s32 set_pad_count(u8 count)
{
    acquire_serial_lock();
    if (count > 4) {
        D_800BB018 = 4;
    } else {
        D_800BB018 = count;
    }
    D_800BBA14 = 0xFE;
    release_serial_lock();
    return 0;
}
