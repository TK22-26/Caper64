#include "common.h"
#include "sdk/pi.h"

void release_pi_access(void)
{
    send_message(&PI_LOCK, NULL, NO_BLOCK);
}
