#include "common.h"
#include "sdk/pfs.h"

s32 pfs_allocate_pages(Pak *pak, PakTable *table, s32 wanted, s32 *first, u8 bank,
                       s32 *allocated, s32 *last)
{
    s32 result = 0;
    s32 page;
    s32 firstPage;
    s32 start;
    s32 previous;

    firstPage = bank ? 1 : pak->firstPage;
    for (page = firstPage; page < PAK_PAGES_PER_BANK; page++) {
        if (table->pages[page].code == PAK_FREE) {
            break;
        }
    }
    if (page == PAK_PAGES_PER_BANK) {
        *first = -1;
        return result;
    }
    *allocated = 1;
    previous = start = page;
    for (page++; *allocated < wanted && page < PAK_PAGES_PER_BANK; page++) {
        if (table->pages[page].code == PAK_FREE) {
            table->pages[previous].index.bank = bank;
            table->pages[previous].index.page = page;
            previous = page;
            (*allocated)++;
        }
    }
    *first = start;
    if (page == PAK_PAGES_PER_BANK && *allocated < wanted) {
        *last = previous;
    } else {
        table->pages[previous].code = PAK_END;
        *last = 0;
    }
    return result;
}
