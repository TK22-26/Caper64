#include "common.h"
#include "sdk/pfs.h"

void pfs_unpack_status(s32 port, PadStatus *status)
{
    PakQuery reply;
    u8 *data = (u8 *)&gPakCommandBuffer;
    s32 i;

    for (i = 0; i < port; i++) {
        data++;
    }
    reply = *(PakQuery *)data;
    status->error = PAD_ERROR(reply);
    if (!status->error) {
        status->type = reply.typeLow | (reply.typeHigh << 8);
        status->status = reply.status;
    }
}
