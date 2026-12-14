#include "common.h"
#include "sdk/timers.h"

void initialize_timers(void)
{
    gSystemTime = 0;
    gLastRetraceCycle = 0;
    gViRetraceCount = 0;
    gTimerHead->next = gTimerHead->prev = gTimerHead;
    gTimerHead->period = gTimerHead->remaining = 0;
    gTimerHead->queue = NULL;
    gTimerHead->message = NULL;
}
