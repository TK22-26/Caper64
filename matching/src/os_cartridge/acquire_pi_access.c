#include "common.h"
#include "sdk/pi.h"

static __inline__ void prepare_pi_access(void)
{
    PI_LOCK_READY = 1;
    create_message_queue(&PI_LOCK, PI_BUFFER, 1);
    send_message(&PI_LOCK, NULL, NO_BLOCK);
}

void acquire_pi_access(void)
{
    void *message;

    if (!PI_LOCK_READY) {
        prepare_pi_access();
    }
    receive_message(&PI_LOCK, &message, BLOCK);
}
