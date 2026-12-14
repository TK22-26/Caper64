#include "room_pak.h"

s32 request_pak_access(s32 flags)
{
    s32 status;
    s32 create, write;

    create = 1;
    if (flags & 2) {
        create = 0;
    }
    write = 0;
    if (flags & 4) {
        write = 1;
    }

    do {
        status = OPEN_GAME_NOTE(write, create);
        status = resolve_pak_status(status, write, create);
        if (flags & 1) {
            break;
        }
    } while (status && status != PAK_CANCEL);
    return status;
}
