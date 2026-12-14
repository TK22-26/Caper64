#include "common.h"
#include "sdk/pfs.h"

s32 pfs_count_links(Pak *pak, PakPage page, PakIndex *index)
{
    u8 bank;
    s32 count = 0;
    s32 i;
    s32 first;
    s32 result;
    s32 group = (page.index.page >> 2) + ((page.index.bank & 7) << 5);

    for (bank = 0; bank < pak->banks; bank++) {
        first = bank ? 1 : pak->firstPage;
        if (bank == page.index.bank ||
            ((index->groups[group] >> (bank % 8)) & 1)) {
            if (bank != index->bank) {
                result = pfs_access_inode(pak, &index->table, DMA_READ, bank);
                if (result && result != PAK_INCONSISTENT) {
                    return result;
                }
                index->bank = bank;
            }
            for (i = first; count < 2 && i < PAK_PAGES_PER_BANK; i++) {
                if (index->table.pages[i].code == page.code) {
                    count++;
                }
            }
            if (count >= 2) {
                return 2;
            }
        }
    }
    return count;
}
