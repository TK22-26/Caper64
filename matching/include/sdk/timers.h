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

extern Timer *D_800909F0;
extern u64 D_800BB0A8;
extern u32 D_800B2FEC;
extern u32 D_800B5950;
extern u32 D_800BBB14;

#define TIMER_HEAD D_800909F0
#define SYSTEM_TIME D_800BB0A8
#define LAST_RETRACE D_800B2FEC
#define RETRACE_COUNT D_800B5950
#define LAST_TIMER_COUNT D_800BBB14

u64 read_system_time(void);
s32 schedule_timer(Timer *timer, u64 delay, u64 period, MessageQueue *queue, void *message);
void initialize_timers(void);
u32 read_count(void);
void set_compare(u32 count);
void arm_timer_compare(u64 delay);
u64 insert_timer(Timer *timer);
void service_timer_interrupt(void);

#endif
