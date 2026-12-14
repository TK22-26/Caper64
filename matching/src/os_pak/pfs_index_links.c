#include "common.h"
#include "sdk/pfs.h"

s32 pfs_index_links(Pak *pak, PakIndex *index)
{
    PakTable table;
    u8 bank;
    s32 first;
    s32 i;
    s32 result;
    PakPage page;

    for (i = 0; i < 256; i++) {
        index->groups[i] = 0;
    }
    index->bank = 0xFF;
    for (bank = 0; bank < pak->banks; bank++) {
        first = bank ? 1 : pak->firstPage;
        result = pfs_access_inode(pak, &table, DMA_READ, bank);
        if (result && result != PAK_INCONSISTENT) {
            return result;
        }
        for (i = first; i < PAK_PAGES_PER_BANK; i++) {
            page = table.pages[i];
            if (page.code >= pak->firstPage && page.index.bank != bank) {
                s32 group = ((page.index.page & 0x7F) >> 2) + ((page.index.bank & 7) << 5);
                index->groups[group] |= 1 << (bank % 8);
            }
        }
    }
    return 0;
}
