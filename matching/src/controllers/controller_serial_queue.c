#include "scheduler.h"
#include "game_controller.h"

MessageQueue *controller_serial_queue(void)
{
    return &gControllerSerialQueue;
}
