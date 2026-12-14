#include "common.h"
#include "sdk/pfs.h"

void prepare_controller_query(u8 command)
{
    u8 *data = (u8 *)&PAK_BUFFER;
    s32 i;
    PadQuery request;

    PAD_COMMAND = command;
    PAK_BUFFER.status = 1;
    request.dummy = PAD_NOP;
    request.tx = 1;
    request.rx = 3;
    request.command = command;
    request.typeLow = PAD_NOP;
    request.typeHigh = PAD_NOP;
    request.status = PAD_NOP;
    request.end = PAD_NOP;
    for (i = 0; i < PAD_COUNT; i++) {
        *(PadQuery *)data = request;
        data += sizeof(request);
    }
    *data = PAD_END;
}
