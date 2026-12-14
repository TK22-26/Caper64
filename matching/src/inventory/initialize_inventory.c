#include "room_inventory.h"

s32 initialize_inventory(void)
{
    D_800C0BA4 = -1;
    D_800B3294 = -1;
    D_800B796C = -1;
    D_800B3310 = 0;
    D_800B595C = NULL;
    return 1;
}
