#include "common.h"
#include "sdk/pfs.h"

void clear_bytes(void *buffer, s32 count);

s32 pfs_check_files(Pak *pak)
{
    PakTable repaired;
    PakTable source;
    PakDirectoryEntry entry;
    PakPage files[16];
    PakIndex index;
    PakPage page;
    u8 bank;
    s32 fixed = 0;
    u8 cached = 0xFE;
    s32 i;
    s32 expected;
    s32 error;
    s32 first;
    s32 result;

    result = pfs_check_id(pak);
    if (result == PAK_CHANGED) {
        result = pfs_load_id(pak);
    }
    if (result) {
        return result;
    }
    result = pfs_index_links(pak, &index);
    if (result) {
        return result;
    }

    /* Each file starts with an unreferenced page and follows a single chain. */
    for (i = 0; i < pak->entries; i++) {
        result = pfs_read_block(pak->queue, pak->port, pak->directory + i, &entry);
        if (result) {
            return result;
        }
        if (!entry.company) {
            error = -1;
            if (!entry.game) {
                continue;
            }
        } else if (!entry.game) {
            error = -1;
        } else {
            error = 0;
            page = entry.first;
            expected = 0;
            bank = 0xFF;
            while (page.code >= pak->firstPage && page.index.bank < pak->banks &&
                   page.index.page && page.index.page < PAK_PAGES_PER_BANK) {
                if (bank != page.index.bank) {
                    bank = page.index.bank;
                    if (cached != bank) {
                        result = pfs_access_inode(pak, &source, DMA_READ, bank);
                        cached = bank;
                    }
                    if (result && result != PAK_INCONSISTENT) {
                        return result;
                    }
                }
                error = pfs_count_links(pak, page, &index) - expected;
                if (error) {
                    break;
                }
                page = source.pages[page.index.page];
                expected = 1;
            }
        }
        if (error || page.code != PAK_END) {
            clear_bytes(&entry, sizeof(entry));
            if (pak->bank) {
                result = pfs_select_bank(pak, 0);
                if (result) {
                    return result;
                }
            }
            result = pfs_write_block(pak->queue, pak->port, pak->directory + i, &entry, 0);
            if (result) {
                return result;
            }
            fixed++;
        }
    }

    /* Rebuild the allocation tables using only surviving directory entries. */
    for (i = 0; i < pak->entries; i++) {
        result = pfs_read_block(pak->queue, pak->port, pak->directory + i, &entry);
        if (result) {
            return result;
        }
        if (entry.company && entry.game && entry.first.code >= (u16)pak->firstPage) {
            files[i].code = entry.first.code;
        } else {
            files[i].code = 0;
        }
    }
    for (bank = 0; bank < pak->banks; bank++) {
        result = pfs_access_inode(pak, &source, DMA_READ, bank);
        if (result && result != PAK_INCONSISTENT) {
            return result;
        }
        first = bank ? 1 : pak->firstPage;
        for (i = 0; i < first; i++) {
            repaired.pages[i].code = source.pages[i].code;
        }
        for (; i < PAK_PAGES_PER_BANK; i++) {
            repaired.pages[i].code = PAK_FREE;
        }
        for (i = 0; i < pak->entries; i++) {
            while (files[i].index.bank == bank && files[i].code >= (u16)pak->firstPage) {
                PakPage next = source.pages[files[i].index.page];

                repaired.pages[files[i].index.page] = next;
                files[i] = next;
            }
        }
        result = pfs_access_inode(pak, &repaired, DMA_WRITE, bank);
        if (result) {
            return result;
        }
    }
    if (fixed) {
        pak->status |= PAK_CORRUPTED;
    } else {
        pak->status &= ~PAK_CORRUPTED;
    }
    return 0;
}
