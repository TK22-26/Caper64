#include "common.h"
#include "sdk/pfs.h"
#include "sdk/memory.h"

s32 pfs_probe_writable(Pak *pak)
{
    u8 pattern[PAK_BLOCK_SIZE];
    u8 readback[PAK_BLOCK_SIZE];
    u8 original[PAK_BLOCK_SIZE];
    s32 i;

    s32 result = pfs_select_bank(pak, 0);
    if (result) {
        return result;
    }
    PAK_TRY(pfs_read_block(pak->queue, pak->port, 0, original));
    for (i = PAK_BLOCK_SIZE - 1; i >= 0; i--) {
        pattern[i] = i;
    }
    PAK_TRY(pfs_write_block(pak->queue, pak->port, 0, pattern, 0));
    PAK_TRY(pfs_read_block(pak->queue, pak->port, 0, readback));
    if (compare_memory_blocks(pattern, readback, PAK_BLOCK_SIZE)) {
        return PAK_WRONG_DEVICE;
    }
    return pfs_write_block(pak->queue, pak->port, 0, original, 0);
}
