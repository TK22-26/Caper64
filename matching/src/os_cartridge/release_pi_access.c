#include "common.h"
#include "sdk/pi.h"

void release_pi_access(void)
{
    send_message(&gPiLock, NULL, NO_BLOCK);
}
