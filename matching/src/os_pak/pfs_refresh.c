#include "common.h"
#include "sdk/pfs.h"

s32 pfs_refresh(Pak *pak)
{
    s32 result;

    if (pak->status & (PAK_INITIALIZED | PAK_INVALID_ID)) {
        result = pfs_load_id(pak);
        if (!result) {
            pak->status &= ~PAK_INVALID_ID;
        }
    } else {
        result = PAK_INVALID;
    }
    return result;
}
