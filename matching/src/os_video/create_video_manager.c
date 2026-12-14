#include "common.h"
#include "sdk/video.h"
#include "sdk/timers.h"
#include "sdk/devices.h"

extern DeviceManager gViManager;
extern Thread gViManagerThread;
extern u64 gViManagerStack[512];
extern MessageQueue gViEventQueue;
extern void *gViEventMessages[5];
extern DeviceMessage gViRetraceMessage;
extern DeviceMessage gViTimerMessage;

void create_video_manager(s32 priority)
{
    s32 oldPriority;
    s32 restorePriority;
    MessageQueue *events;
    u32 saved;

    if (gViManager.active) {
        return;
    }
    initialize_timers();
    events = &gViEventQueue;
    gVerticalOffset = 0;
    create_message_queue(events, gViEventMessages, 5);
    gViRetraceMessage.type = VIDEO_RETRACE;
    gViRetraceMessage.priority = 0;
    gViRetraceMessage.reply = NULL;
    gViTimerMessage.type = VIDEO_TIMER;
    gViTimerMessage.priority = 0;
    gViTimerMessage.reply = NULL;
    register_event(7, events, &gViRetraceMessage);
    register_event(3, events, &gViTimerMessage);

    restorePriority = -1;
    oldPriority = get_thread_priority(NULL);
    if (oldPriority < priority) {
        restorePriority = oldPriority;
        set_thread_priority(NULL, priority);
    }
    saved = disable_interrupts();
    gViManager.active = 1;
    gViManager.thread = &gViManagerThread;
    gViManager.commands = events;
    gViManager.events = events;
    gViManager.access = NULL;
    gViManager.dma = NULL;
    gViManager.handleDma = NULL;
    initialize_thread(&gViManagerThread, 0, video_manager_loop, &gViManager,
                      &gViManagerStack[512], priority);
    initialize_video_contexts();
    start_thread(&gViManagerThread);
    restore_interrupts(saved);
    if (restorePriority != -1) {
        set_thread_priority(NULL, restorePriority);
    }
}
