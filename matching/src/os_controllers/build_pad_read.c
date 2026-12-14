#include "common.h"
#include "sdk/controllers.h"

void build_pad_read(void)
{
    u8 *data = (u8 *)&PAD_BUFFER;
    s32 i;
    PadRead request;

    for (i = 14; i >= 0; i--) {
        PAD_BUFFER.words[i] = 0;
    }
    PAD_BUFFER.status = 1;
    request.dummy = PAD_NOP;
    request.tx = 1;
    request.rx = 4;
    request.command = PAD_READ;
    request.buttons = 0xFFFF;
    request.x = -1;
    request.y = -1;
    for (i = 0; i < PAD_COUNT; i++) {
        *(PadRead *)data = request;
        data += sizeof(request);
    }
    *data = PAD_END;
}
