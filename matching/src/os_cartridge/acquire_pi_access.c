#include "common.h"
#include "sdk/pi.h"

static __inline__ void prepare_pi_access(void)
{
    gPiLockReady = 1;
    create_message_queue(&gPiLock, gPiLockMessages, 1);
    send_message(&gPiLock, NULL, NO_BLOCK);
}

void acquire_pi_access(void)
{
    void *message;

    if (!gPiLockReady) {
        prepare_pi_access();
    }
    receive_message(&gPiLock, &message, BLOCK);
}
