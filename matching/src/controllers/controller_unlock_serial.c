#include "scheduler.h"
#include "game_controller.h"

void controller_unlock_serial(void)
{
    gControllerSerialState = 0;
}
