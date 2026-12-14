#include "common.h"
#include "sdk/pi.h"

void initialize_pi_access(void)
{
    gPiLockReady = 1;
    create_message_queue(&gPiLock, gPiLockMessages, 1);
    send_message(&gPiLock, NULL, NO_BLOCK);
}
