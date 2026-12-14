#include "common.h"
#include "sdk/pfs.h"

void pfs_pack_status(s32 port, u8 command)
{
    PakQuery request;
    u8 *data;
    s32 i;

    PAD_COMMAND = PAD_END;
    PAK_BUFFER.status = 1;
    data = (u8 *)&PAK_BUFFER;
    request.tx = 1;
    request.rx = 3;
    request.command = command;
    request.typeLow = PAD_NOP;
    request.typeHigh = PAD_NOP;
    request.status = PAD_NOP;
    for (i = 0; i < port; i++) {
        *data++ = 0;
    }
    *(PakQuery *)data = request;
    data += sizeof(request);
    *data = PAD_END;
}
