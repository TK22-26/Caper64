#include "common.h"
#include "sdk/pi.h"

extern Thread gPiManagerThread;
extern u64 gPiManagerStack[512];
extern MessageQueue gPiEventQueue;
extern void *gPiEventMessages[1];

void pi_initialize_manager(s32 priority, MessageQueue *commands, void **items, s32 count)
{
    s32 oldPriority;
    s32 restorePriority;
    u32 saved;

    if (gPiManager.active) {
        return;
    }
    create_message_queue(commands, items, count);
    create_message_queue(&gPiEventQueue, gPiEventMessages, 1);
    if (!gPiLockReady) {
        initialize_pi_access();
    }
    register_event(8, &gPiEventQueue, (void *)0x22222222);
    restorePriority = -1;
    oldPriority = get_thread_priority(NULL);
    if (oldPriority < priority) {
        restorePriority = oldPriority;
        set_thread_priority(NULL, priority);
    }

    saved = disable_interrupts();
    gPiManager.active = 1;
    gPiManager.thread = &gPiManagerThread;
    gPiManager.commands = commands;
    gPiManager.events = &gPiEventQueue;
    gPiManager.access = &gPiLock;
    gPiManager.dma = start_pi_transfer;
    gPiManager.handleDma = pi_start_dma;
    initialize_thread(&gPiManagerThread, 0, pi_device_worker, &gPiManager,
                      &gPiManagerStack[512], priority);
    start_thread(&gPiManagerThread);
    restore_interrupts(saved);
    if (restorePriority != -1) {
        set_thread_priority(NULL, restorePriority);
    }
}
