#include "common.h"
#include "sdk/serial.h"

void create_serial_lock(void)
{
    SERIAL_LOCK_READY = 1;
    create_message_queue(&SERIAL_LOCK, SERIAL_BUFFER, 1);
    send_message(&SERIAL_LOCK, NULL, NO_BLOCK);
}
