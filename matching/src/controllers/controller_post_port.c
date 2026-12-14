#include "scheduler.h"

void controller_post_port(s32 port)
{
    D_80095B20.type = 5;
    D_80095B20.port = port;
    send_message(&D_800956D0, &D_80095B20, NO_BLOCK);
}
