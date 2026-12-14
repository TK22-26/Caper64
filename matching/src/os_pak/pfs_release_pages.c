#include "common.h"
#include "sdk/pfs.h"

s32 pfs_release_pages(Pak *pak, PakTable *table, u8 page, u8 bank, PakPage *next)
{
    PakPage current;
    PakPage last;

    current.code = bank << 8 | page;
    do {
        last = current;
        current = table->pages[last.index.page];
        table->pages[last.index.page].code = PAK_FREE;
    } while (current.code >= pak->firstPage && current.index.bank == bank);
    *next = current;
    return 0;
}
