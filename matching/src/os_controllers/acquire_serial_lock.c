#include "common.h"
#include "sdk/serial.h"

static __inline__ void prepare_serial_lock(void)
{
    SERIAL_LOCK_READY = 1;
    create_message_queue(&SERIAL_LOCK, SERIAL_BUFFER, 1);
    send_message(&SERIAL_LOCK, NULL, NO_BLOCK);
}

void acquire_serial_lock(void)
{
    void *message;

    if (!SERIAL_LOCK_READY) {
        prepare_serial_lock();
    }
    receive_message(&SERIAL_LOCK, &message, BLOCK);
}
