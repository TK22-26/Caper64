#include "common.h"
#include "sdk/timers.h"

void arm_timer_compare(u64 delay)
{
    u32 saved;
    u64 deadline;

    if (delay < 468) {
        delay = 468;
    }
    saved = disable_interrupts();
    gLastTimerCount = read_count();
    deadline = gLastTimerCount + delay;
    set_compare((u32)deadline);
    restore_interrupts(saved);
}
