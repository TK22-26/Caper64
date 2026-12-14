#include "common.h"
#include "sdk/timers.h"

void initialize_timers(void)
{
    SYSTEM_TIME = 0;
    LAST_RETRACE = 0;
    RETRACE_COUNT = 0;
    TIMER_HEAD->next = TIMER_HEAD->prev = TIMER_HEAD;
    TIMER_HEAD->period = TIMER_HEAD->remaining = 0;
    TIMER_HEAD->queue = NULL;
    TIMER_HEAD->message = NULL;
}
