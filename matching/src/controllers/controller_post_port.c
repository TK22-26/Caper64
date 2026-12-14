#include "scheduler.h"

void controller_post_port(s32 port)
{
    gControllerRequest.type = 5;
    gControllerRequest.port = port;
    send_message(&gControllerWorkerQueue, &gControllerRequest, NO_BLOCK);
}
