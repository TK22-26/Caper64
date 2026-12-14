#include "common.h"
#include "sdk/pi.h"

MessageQueue *active_callback_value(void)
{
    if (!PI_MANAGER.active) {
        return NULL;
    }
    return PI_MANAGER.commands;
}
