#include "common.h"
#include "sdk/timers.h"

u64 read_system_time(void)
{
    u32 saved = disable_interrupts();
    u32 elapsed = read_count() - LAST_RETRACE;
    u64 time = SYSTEM_TIME;

    restore_interrupts(saved);
    return time + elapsed;
}
