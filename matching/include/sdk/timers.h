#ifndef CAPER64_SDK_TIMERS_H
#define CAPER64_SDK_TIMERS_H

#include "sdk/messages.h"

typedef struct Timer Timer;
struct Timer {
    Timer *next;
    Timer *prev;
    u64 period;
    u64 remaining;
    MessageQueue *queue;
    void *message;
};

extern Timer *gTimerHead;
extern u64 gSystemTime;
extern u32 gLastRetraceCycle;
extern u32 gViRetraceCount;
extern u32 gLastTimerCount;

u64 read_system_time(void);
s32 schedule_timer(Timer *timer, u64 delay, u64 period, MessageQueue *queue, void *message);
void initialize_timers(void);
u32 read_count(void);
void set_compare(u32 count);
void arm_timer_compare(u64 delay);
u64 insert_timer(Timer *timer);
void service_timer_interrupt(void);

#endif
