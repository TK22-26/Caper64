#include "common.h"
#include "sdk/timers.h"

/* Each timer stores the distance from the previous deadline. */
u64 insert_timer(Timer *timer)
{
    u32 saved = disable_interrupts();
    Timer *at = TIMER_HEAD->next;
    u64 remaining = timer->remaining;

    while (at != TIMER_HEAD && at->remaining < remaining) {
        remaining -= at->remaining;
        at = at->next;
    }
    timer->remaining = remaining;
    if (at != TIMER_HEAD) {
        at->remaining -= remaining;
    }
    timer->next = at;
    timer->prev = at->prev;
    at->prev->next = timer;
    at->prev = timer;
    restore_interrupts(saved);
    return remaining;
}
