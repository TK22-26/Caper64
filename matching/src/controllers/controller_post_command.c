#include "scheduler.h"
#include "game_controller.h"

void controller_post_command(s32 port, u32 command, void *buffer, u32 size)
{
    gControllerRequest.type = 6;
    gControllerRequest.port = port;
    gControllerRequest.command = command;
    gControllerRequest.buffer = buffer;
    gControllerRequest.size = size;
    send_message(&gControllerWorkerQueue, &gControllerRequest, NO_BLOCK);
}
