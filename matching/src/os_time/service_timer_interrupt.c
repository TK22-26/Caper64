#include "common.h"
#include "sdk/timers.h"

void service_timer_interrupt(void)
{
    Timer *timer;
    u32 now;
    u32 elapsed;

    if (gTimerHead->next == gTimerHead) {
        return;
    }
    for (;;) {
        timer = gTimerHead->next;
        if (timer == gTimerHead) {
            set_compare(0);
            gLastTimerCount = 0;
            break;
        }

        now = read_count();
        elapsed = now - gLastTimerCount;
        gLastTimerCount = now;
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
