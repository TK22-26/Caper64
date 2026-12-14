#include "common.h"
#include "sdk/kernel.h"

void initialize_thread(Thread *thread, s32 id, ThreadEntry *entry, void *argument,
                       void *stack, s32 priority)
{
    u32 saved;

    thread->id = id;
    thread->priority = priority;
    thread->next = NULL;
    thread->queue = NULL;
    thread->context.pc = (u32)entry;
    thread->context.a0 = (s64)(s32)argument;
    thread->context.sp = (s64)(s32)stack - 16;
    thread->context.ra = (s64)(s32)cleanup_thread;
    thread->context.status = 0xFF03;
    thread->context.interruptMask = 0x3F;
    thread->context.fpcsr = 0x01000800;
    thread->usesFpu = 0;
    thread->state = THREAD_STOPPED;
    thread->flags = 0;
    saved = disable_interrupts();
    thread->activeNext = ACTIVE_THREADS;
    ACTIVE_THREADS = thread;
    restore_interrupts(saved);
}
