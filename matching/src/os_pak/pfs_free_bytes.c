#include "common.h"
#include "sdk/pfs.h"

s32 pfs_free_bytes(Pak *pak, s32 *available)
{
    PakTable table;
    s32 freePages = 0;
    s32 page;
    s32 first;
    u8 bank;

    if (!(pak->status & PAK_INITIALIZED)) {
        return PAK_INVALID;
    }
    PAK_TRY(pfs_check_id(pak));
    for (bank = 0; bank < pak->banks; bank++) {
        PAK_TRY(pfs_access_inode(pak, &table, DMA_READ, bank));
        first = bank ? 1 : pak->firstPage;
        for (page = first; page < PAK_PAGES_PER_BANK; page++) {
            if (table.pages[page].code == PAK_FREE) {
                freePages++;
            }
        }
    }
    *available = freePages * PAK_PAGE_SIZE;
    return 0;
}
