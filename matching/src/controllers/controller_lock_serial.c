#include "scheduler.h"
#include "game_controller.h"

void controller_lock_serial(void)
{
    MessageQueue *queue = controller_serial_queue();

    while (gControllerSerialState) {
    }
    gControllerSerialState = 1;
    while (receive_message(queue, NULL, NO_BLOCK) == 0) {
    }
}
