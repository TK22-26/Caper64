#include "common.h"
#include "sdk/serial.h"

static __inline__ void prepare_serial_lock(void)
{
    gSerialLockReady = 1;
    create_message_queue(&gSerialLock, gSerialLockMessages, 1);
    send_message(&gSerialLock, NULL, NO_BLOCK);
}

void acquire_serial_lock(void)
{
    void *message;

    if (!gSerialLockReady) {
        prepare_serial_lock();
    }
    receive_message(&gSerialLock, &message, BLOCK);
}
