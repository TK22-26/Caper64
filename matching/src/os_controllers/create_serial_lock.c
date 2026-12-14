#include "common.h"
#include "sdk/serial.h"

void create_serial_lock(void)
{
    gSerialLockReady = 1;
    create_message_queue(&gSerialLock, gSerialLockMessages, 1);
    send_message(&gSerialLock, NULL, NO_BLOCK);
}
