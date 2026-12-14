#include "scheduler.h"

void controller_lock_serial(void)
{
    MessageQueue *queue = controller_serial_queue();

    while (D_800C06A8) {
    }
    D_800C06A8 = 1;
    while (receive_message(queue, NULL, NO_BLOCK) == 0) {
    }
}
