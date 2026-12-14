#include "common.h"
#include "sdk/pfs.h"

s32 pfs_select_bank(Pak *pak, u8 bank)
{
    u8 block[PAK_BLOCK_SIZE];
    s32 i;
    s32 result;

    for (i = PAK_BLOCK_SIZE - 1; i >= 0; i--) {
        block[i] = bank;
    }
    result = pfs_write_block(pak->queue, pak->port, PAK_BANK_SELECT, block, 0);
    if (!result) {
        pak->bank = bank;
    }
    return result;
}
