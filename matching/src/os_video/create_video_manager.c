#include "common.h"
#include "sdk/video.h"
#include "sdk/timers.h"
#include "sdk/devices.h"

extern DeviceManager D_80090A00;
extern Thread D_800B1B28;
extern u64 D_800B1CE0[512];
extern MessageQueue D_800B2CE0;
extern void *D_800B2CF8[5];
extern DeviceMessage D_800B2D10;
extern DeviceMessage D_800B2D28;

void video_manager_loop(void *argument);

void create_video_manager(s32 priority)
{
    s32 oldPriority;
    s32 restorePriority;
    MessageQueue *events;
    u32 saved;

    if (D_80090A00.active) {
        return;
    }
    initialize_timers();
    events = &D_800B2CE0;
    VIDEO_OFFSET = 0;
    create_message_queue(events, D_800B2CF8, 5);
    D_800B2D10.type = VIDEO_RETRACE;
    D_800B2D10.priority = 0;
    D_800B2D10.reply = NULL;
    D_800B2D28.type = VIDEO_TIMER;
    D_800B2D28.priority = 0;
    D_800B2D28.reply = NULL;
    register_event(7, events, &D_800B2D10);
    register_event(3, events, &D_800B2D28);

    restorePriority = -1;
    oldPriority = get_thread_priority(NULL);
    if (oldPriority < priority) {
        restorePriority = oldPriority;
        set_thread_priority(NULL, priority);
    }
    saved = disable_interrupts();
    D_80090A00.active = 1;
    D_80090A00.thread = &D_800B1B28;
    D_80090A00.commands = events;
    D_80090A00.events = events;
    D_80090A00.access = NULL;
    D_80090A00.dma = NULL;
    D_80090A00.handleDma = NULL;
    initialize_thread(&D_800B1B28, 0, video_manager_loop, &D_80090A00,
                      &D_800B1CE0[512], priority);
    initialize_video_contexts();
    start_thread(&D_800B1B28);
    restore_interrupts(saved);
    if (restorePriority != -1) {
        set_thread_priority(NULL, restorePriority);
    }
}
