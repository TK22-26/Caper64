#include "common.h"
#include "sdk/pi.h"

MessageQueue *active_callback_value(void)
{
    if (!gPiManager.active) {
        return NULL;
    }
    return gPiManager.commands;
}
