#include "game_controller.h"
#include "scheduler.h"

extern void *gControllerSerialMessages[8];

void controller_worker(void *argument)
{
    void *event;
#if REVISION == 11
    s32 stopped = 0;
#endif

    for (;;) {
        receive_message(&gControllerWorkerQueue, &event, BLOCK);
#if REVISION == 11
        if (stopped) {
            continue;
        }
#endif
        switch (*(s16 *)event) {
        case SCENE_RETRACE:
            if (!gControllerSerialState) {
                gControllerSerialState = 2;
                request_pad_read(&gControllerSerialQueue);
                receive_message(&gControllerSerialQueue, gControllerSerialMessages, BLOCK);
                parse_pad_input(gControllerInputs);
                gControllerSerialState = 0;
            }
            break;
#if REVISION == 11
        case SCENE_RESET:
            stopped = 1;
            break;
#endif
        }
    }
}
