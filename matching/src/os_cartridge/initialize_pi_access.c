#include "common.h"
#include "sdk/pi.h"

void initialize_pi_access(void)
{
    PI_LOCK_READY = 1;
    create_message_queue(&PI_LOCK, PI_BUFFER, 1);
    send_message(&PI_LOCK, NULL, NO_BLOCK);
}
