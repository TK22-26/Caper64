#include "scheduler.h"

void controller_unlock_serial(void)
{
    D_800C06A8 = 0;
}
