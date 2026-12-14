#ifndef CAPER64_SDK_SCHEDULER_H
#define CAPER64_SDK_SCHEDULER_H

#include "sdk/video.h"
#include "sdk/hardware.h"

typedef struct {
    u32 type;
    u32 flags;
    void *boot;
    u32 bootSize;
    void *code;
    u32 codeSize;
    void *codeData;
    u32 codeDataSize;
    void *stack;
    u32 stackSize;
    void *output;
    u64 *outputSize;
    void *data;
    u32 dataSize;
    void *yield;
    u32 yieldSize;
} SignalTask;

typedef struct ScheduledTask ScheduledTask;
struct ScheduledTask {
    ScheduledTask *next;
    u32 state;
    u32 flags;
    void *framebuffer;
    SignalTask task;
    MessageQueue *reply;
    void *message;
};

typedef struct SchedulerClient SchedulerClient;
struct SchedulerClient {
    SchedulerClient *next;
    MessageQueue *queue;
};

typedef struct {
    u16 type;
    u8 reserved[30];
} SchedulerMessage;

typedef struct {
    SchedulerMessage retrace;
    SchedulerMessage reset;
    MessageQueue events;
    void *eventBuffer[8];
    MessageQueue commands;
    void *commandBuffer[8];
    Thread thread;
    SchedulerClient *clients;
    ScheduledTask *audio;
    ScheduledTask *graphics;
    ScheduledTask *audioTail;
    ScheduledTask *graphicsTail;
    ScheduledTask *sp;
    ScheduledTask *dp;
    s32 frames;
    s32 audioPending;
} Scheduler;

enum {
    TASK_GRAPHICS = 1,
    TASK_AUDIO = 2,
    NEEDS_DP = 1,
    NEEDS_SP = 2,
    NEEDS_BOTH = 3,
    TASK_DRAM = 4,
    TASK_TYPE_MASK = 7,
    TASK_PARALLEL = 0x10,
    TASK_LAST = 0x20,
    TASK_SWAP = 0x40,
    TASK_YIELD = 0x10,
    TASK_YIELDED = 0x20
};

enum {
    SCHED_RETRACE = 666,
    SCHED_SP = 667,
    SCHED_DP = 668,
    SCHED_RESET = 669
};

u32 change_interrupt_mask(u32 mask);
void create_video_manager(s32 priority);
void write_back_all_data_cache(void);
void prepare_signal_task(SignalTask *task);
void resume_signal_processor(SignalTask *task);
void request_task_yield(void);
s32 task_yielded(SignalTask *task);

void scheduler_event_loop(void *argument);
void scheduler_retrace(Scheduler *scheduler);
void scheduler_sp_done(Scheduler *scheduler);
void scheduler_dp_done(Scheduler *scheduler);
void enqueue_scheduler_task(Scheduler *scheduler, ScheduledTask *task);
s32 complete_scheduler_task(Scheduler *scheduler, ScheduledTask *task);
void yield_scheduler_graphics(Scheduler *scheduler);
void dispatch_scheduler_tasks(Scheduler *scheduler, ScheduledTask *sp, ScheduledTask *dp);
s32 choose_scheduler_tasks(Scheduler *scheduler, ScheduledTask **sp, ScheduledTask **dp,
                           s32 available);

static __inline__ s32 available_processors(Scheduler *scheduler)
{
    s32 available = scheduler->sp ? 0 : NEEDS_SP;
    if (!scheduler->dp) {
        available |= NEEDS_DP;
    }
    return available;
}

static __inline__ ScheduledTask *ready_frame(ScheduledTask *task)
{
    if (task) {
        return current_framebuffer() == pending_framebuffer() ? task : NULL;
    }
    return NULL;
}

#endif
