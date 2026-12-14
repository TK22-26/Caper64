#include "common.h"
#include "sdk/pfs.h"
#include "sdk/memory.h"

s32 pfs_allocate_file(Pak *pak, u16 company, u32 game, const u8 *name,
                      const u8 *extension, s32 size, s32 *number)
{
    PakTable table;
    PakTable previous;
    PakDirectoryEntry entry;
    s32 available;
    s32 start;
    s32 allocated;
    s32 last;
    PakPage first;
    s32 previousPage = 0;
    u8 previousBank = 0;
    s32 usedBanks = 0;
    s32 wanted;
    u8 bank;
    s32 result;

    if (!company || !game) {
        return PAK_INVALID;
    }
    wanted = (size + PAK_PAGE_SIZE - 1) / PAK_PAGE_SIZE;
    result = pfs_find_file(pak, company, game, name, extension, number);
    if (result) {
        if (result != PAK_INVALID) {
            return result;
        }
    }
    if (*number != -1) {
        return PAK_FILE_EXISTS;
    }
    pfs_free_bytes(pak, &available);
    if (available < size) {
        return PAK_FULL;
    }
    if (!wanted) {
        return PAK_INVALID;
    }
    result = pfs_find_file(pak, 0, 0, NULL, NULL, number);
    if (result) {
        if (result != PAK_INVALID) {
            return result;
        }
    }
    if (*number == -1) {
        return PAK_DIRECTORY_FULL;
    }
    for (bank = 0; bank < pak->banks; bank++) {
        result = pfs_access_inode(pak, &table, DMA_READ, bank);
        if (result) {
            return result;
        }
        result = pfs_allocate_pages(pak, &table, wanted, &start, bank, &allocated, &last);
        if (result) {
            return result;
        }
        if (start == -1) {
            continue;
        }
        if (usedBanks) {
            previous.pages[previousPage].index.bank = bank;
            previous.pages[previousPage].index.page = start;
            result = pfs_access_inode(pak, &previous, DMA_WRITE, previousBank);
            if (result) {
                return result;
            }
        } else {
            first.index.bank = bank;
            first.index.page = start;
        }
        if (allocated >= wanted) {
            wanted = 0;
            result = pfs_access_inode(pak, &table, DMA_WRITE, bank);
            if (result) {
                return result;
            }
            break;
        }
        copy_memory_blocks(&table, &previous, sizeof(table));
        previousPage = last;
        previousBank = bank;
        usedBanks++;
        wanted -= allocated;
    }
    if (wanted > 0 || start == -1) {
        return PAK_INCONSISTENT;
    }
    /* The original allocator writes these fields without clearing the status byte. */
    entry.company = company;
    entry.game = game;
    entry.first = first;
    entry.checksum = 0;
    copy_memory_blocks(name, entry.name, sizeof(entry.name));
    copy_memory_blocks(extension, entry.extension, sizeof(entry.extension));
    return pfs_write_block(pak->queue, pak->port, pak->directory + *number, &entry, 0);
}
