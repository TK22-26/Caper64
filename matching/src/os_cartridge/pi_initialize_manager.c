#include "common.h"
#include "sdk/pi.h"

extern Thread D_800B08F0;
extern u64 D_800B0AA0[512];
extern MessageQueue D_800B1AA0;
extern void *D_800B1AB8[1];

void pi_initialize_manager(s32 priority, MessageQueue *commands, void **items, s32 count)
{
    s32 oldPriority;
    s32 restorePriority;
    u32 saved;

    if (PI_MANAGER.active) {
        return;
    }
    create_message_queue(commands, items, count);
    create_message_queue(&D_800B1AA0, D_800B1AB8, 1);
    if (!PI_LOCK_READY) {
        initialize_pi_access();
    }
    register_event(8, &D_800B1AA0, (void *)0x22222222);
    restorePriority = -1;
    oldPriority = get_thread_priority(NULL);
    if (oldPriority < priority) {
        restorePriority = oldPriority;
        set_thread_priority(NULL, priority);
    }

    saved = disable_interrupts();
    PI_MANAGER.active = 1;
    PI_MANAGER.thread = &D_800B08F0;
    PI_MANAGER.commands = commands;
    PI_MANAGER.events = &D_800B1AA0;
    PI_MANAGER.access = &PI_LOCK;
    PI_MANAGER.dma = start_pi_transfer;
    PI_MANAGER.handleDma = pi_start_dma;
    initialize_thread(&D_800B08F0, 0, pi_device_worker, &PI_MANAGER,
                      &D_800B0AA0[512], priority);
    start_thread(&D_800B08F0);
    restore_interrupts(saved);
    if (restorePriority != -1) {
        set_thread_priority(NULL, restorePriority);
    }
}
