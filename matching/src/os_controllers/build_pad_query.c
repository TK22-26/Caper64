#include "common.h"
#include "sdk/controllers.h"

void build_pad_query(u8 command)
{
    u8 *data;
    s32 i;
    PadQuery request;

    for (i = 14; i >= 0; i--) {
        PAD_BUFFER.words[i] = 0;
    }
    PAD_BUFFER.status = 1;
    data = (u8 *)&PAD_BUFFER;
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
