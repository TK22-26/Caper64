#include "common.h"
#include "sdk/serial.h"

void release_serial_lock(void)
{
    send_message(&SERIAL_LOCK, NULL, NO_BLOCK);
}
