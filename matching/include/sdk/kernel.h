#ifndef CAPER64_SDK_KERNEL_H
#define CAPER64_SDK_KERNEL_H

#include "sdk/interrupts.h"

typedef struct Thread Thread;
struct Thread {
    Thread *next;
    s32 priority;
    Thread **queue;
    Thread *activeNext;
    u16 state;
    u16 flags;
    s32 id;
    s32 usesFpu;
    struct {
        u64 at, v0, v1, a0, a1, a2, a3;
        u64 t0, t1, t2, t3, t4, t5, t6, t7;
        u64 s0, s1, s2, s3, s4, s5, s6, s7;
        u64 t8, t9, gp, sp, fp, ra, lo, hi;
        u32 status, pc, cause, badAddress, interruptMask, fpcsr;
        u64 floatingPoint[16];
    } context;
};

enum {
    THREAD_STOPPED = 1,
    THREAD_RUNNABLE = 2,
    THREAD_RUNNING = 4,
    THREAD_WAITING = 8
};

extern Thread D_800909D0;
extern Thread *D_800909D8;
extern Thread *D_800909DC;
extern Thread *D_800909E0;

#define THREAD_TAIL D_800909D0
#define RUN_QUEUE D_800909D8
#define ACTIVE_THREADS D_800909DC
#define RUNNING_THREAD D_800909E0

void save_thread_context(Thread **queue);
void enqueue_thread(Thread **queue, Thread *thread);
Thread *pop_thread(Thread **queue);
void start_thread(Thread *thread);
void detach_thread(Thread **queue, Thread *thread);
void yield_running_thread(void);
void dispatch_thread(void);
void cleanup_thread(void);
typedef void ThreadEntry(void *argument);
void initialize_thread(Thread *thread, s32 id, ThreadEntry *entry, void *argument,
                       void *stack, s32 priority);
s32 get_thread_priority(Thread *thread);
void set_thread_priority(Thread *thread, s32 priority);

#endif
