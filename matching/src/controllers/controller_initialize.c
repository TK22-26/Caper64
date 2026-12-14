#include "game_controller.h"
#include "scheduler.h"
#include "sdk/pfs.h"

typedef struct {
    s32 rumble;
    u8 reserved[20];
} ControllerPort;

extern void *gControllerWorkerMessages[8], *gControllerSerialMessages[8];
extern PadStatus gControllerStatus[4];
extern Pak gControllerPaks[4];
extern Thread gControllerThread;
extern SceneClient gControllerSchedulerClient;
extern ControllerPort gControllerPorts[4];
/* The controller stack ends just before the inventory art pointer. */
extern void *gInspectionTextDirectory;

s32 controller_initialize(s32 *count, s32 priority)
{
    u8 connected;
    s32 done;
    s32 port;

    *count = 0;
    create_message_queue(&gControllerSerialQueue, gControllerSerialMessages, 8);
    register_event(5, &gControllerSerialQueue, NULL);
    initialize_controller_ports(&gControllerSerialQueue, &connected, gControllerStatus);

    done = 0;
    for (port = 0; !done && port < 4; port++) {
        if (((connected >> port) & 1) && !(gControllerStatus[port].error & 8) &&
            (gControllerStatus[port].type & 0x1F07) == 5) {
            (*count)++;
            gControllerPorts[port].rumble = 0;
            if (pfs_initialize(&gControllerSerialQueue, &gControllerPaks[port], port) == PAK_WRONG_DEVICE &&
                rumble_initialize(&gControllerSerialQueue, &gControllerPaks[port], port) == 0) {
                gControllerPorts[port].rumble = 1;
            }
        } else {
            done = 1;
        }
    }
    gActivePadCount = *count;
    set_pad_count(gActivePadCount);

    create_message_queue(&gControllerWorkerQueue, gControllerWorkerMessages, 8);
    scheduler_add_client(&gSceneScheduler, &gControllerSchedulerClient, &gControllerWorkerQueue);
    gControllerSerialState = 0;
    initialize_thread(&gControllerThread, 1, controller_worker, NULL, &gInspectionTextDirectory, priority);
    start_thread(&gControllerThread);
    return 1;
}
