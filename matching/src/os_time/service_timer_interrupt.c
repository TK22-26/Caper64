#include "common.h"
#include "sdk/timers.h"

void service_timer_interrupt(void)
{
    Timer *timer;
    u32 now;
    u32 elapsed;

    if (TIMER_HEAD->next == TIMER_HEAD) {
        return;
    }
    for (;;) {
        timer = TIMER_HEAD->next;
        if (timer == TIMER_HEAD) {
            set_compare(0);
            LAST_TIMER_COUNT = 0;
            break;
        }

        now = read_count();
        elapsed = now - LAST_TIMER_COUNT;
        LAST_TIMER_COUNT = now;
        if (elapsed < timer->remaining) {
            timer->remaining -= elapsed;
            arm_timer_compare(timer->remaining);
            break;
        }

        timer->prev->next = timer->next;
        timer->next->prev = timer->prev;
        timer->next = NULL;
        timer->prev = NULL;
        if (timer->queue != NULL) {
            send_message(timer->queue, timer->message, NO_BLOCK);
        }
        if (timer->period != 0) {
            timer->remaining = timer->period;
            insert_timer(timer);
        }
    }
}
