#include "common.h"
#include "sdk/timers.h"

s32 schedule_timer(Timer *timer, u64 delay, u64 period, MessageQueue *queue, void *message)
{
    u32 saved;
    Timer *first;

    timer->next = NULL;
    timer->prev = NULL;
    timer->remaining = delay;
    timer->period = period;
    if (!delay) {
        timer->remaining = period;
    }
    timer->queue = queue;
    timer->message = message;

    saved = disable_interrupts();
    if (TIMER_HEAD->next != TIMER_HEAD) {
        u32 elapsed;
        first = TIMER_HEAD->next;
        elapsed = read_count() - LAST_TIMER_COUNT;
        if (elapsed < first->remaining) {
            first->remaining -= elapsed;
        } else {
            first->remaining = 1;
        }
    }
    insert_timer(timer);
    arm_timer_compare(TIMER_HEAD->next->remaining);
    restore_interrupts(saved);
    return 0;
}
