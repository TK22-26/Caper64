#include "scheduler.h"

void controller_post_command(s32 port, u32 command, void *buffer, u32 size)
{
    D_80095B20.type = 6;
    D_80095B20.port = port;
    D_80095B20.command = command;
    D_80095B20.buffer = buffer;
    D_80095B20.size = size;
    send_message(&D_800956D0, &D_80095B20, NO_BLOCK);
}
