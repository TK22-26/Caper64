#include "common.h"
#include "sdk/pfs.h"
#include "sdk/memory.h"

s32 pfs_check_id(Pak *pak)
{
    u8 id[PAK_BLOCK_SIZE];
    s32 result;

    if (pak->bank != 0) {
        result = pfs_select_bank(pak, 0);
        if (result == PAK_CHANGED) {
            result = pfs_select_bank(pak, 0);
        }
        if (result) {
            return result;
        }
    }
    result = pfs_read_block(pak->queue, pak->port, 1, id);
    if (result) {
        if (result != PAK_CHANGED) {
            return result;
        }
        result = pfs_read_block(pak->queue, pak->port, 1, id);
        if (result) {
            return result;
        }
    }
    if (compare_memory_blocks(pak->id, id, PAK_BLOCK_SIZE)) {
        return PAK_CHANGED;
    }
    return 0;
}
