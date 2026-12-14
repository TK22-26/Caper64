#include "common.h"
#include "sdk/pfs.h"

void parse_controller_reply(u8 *connected, PadStatus *status)
{
    u8 mask = 0;
    u8 *data = (u8 *)&gPakCommandBuffer;
    s32 i;
    PadQuery reply;

    for (i = 0; i < gPadCount; i++, data += sizeof(reply), status++) {
        reply = *(PadQuery *)data;
        status->error = PAD_ERROR(reply);
        if (status->error == 0) {
            status->type = reply.typeLow | (reply.typeHigh << 8);
            status->status = reply.status;
            mask |= 1 << i;
        }
    }
    *connected = mask;
}
