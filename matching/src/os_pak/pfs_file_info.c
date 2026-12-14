#include "common.h"
#include "sdk/pfs.h"
#include "sdk/memory.h"

s32 pfs_file_info(Pak *pak, s32 number, PakFileInfo *info)
{
    PakTable table;
    PakDirectoryEntry entry;
    PakPage page;
    u8 bank;
    s32 count;
    s32 result;

    if (number >= pak->entries || number < 0) {
        return PAK_INVALID;
    }
    if (!(pak->status & PAK_INITIALIZED)) {
        return PAK_INVALID;
    }
    result = pfs_check_id(pak);
    if (result) {
        return result;
    }
    if (pak->bank) {
        result = pfs_select_bank(pak, 0);
        if (result) {
            return result;
        }
    }
    result = pfs_read_block(pak->queue, pak->port, pak->directory + number, &entry);
    if (result) {
        return result;
    }
    if (!entry.company || !entry.game) {
        return PAK_INVALID;
    }
    count = 0;
    page = entry.first;
    bank = 0xFF;
    for (;;) {
        if (page.code < pak->firstPage) {
            goto file_size;
        }
        if (page.index.bank != bank) {
            bank = page.index.bank;
            result = pfs_access_inode(pak, &table, DMA_READ, bank);
            if (result) {
                return result;
            }
        }
        page = table.pages[page.index.page];
        count++;
    }
file_size:
    if (page.code != PAK_END) {
        return PAK_INCONSISTENT;
    }
    info->size = count * PAK_PAGE_SIZE;
    info->company = entry.company;
    info->game = entry.game;
    copy_memory_blocks(entry.name, info->name, sizeof(entry.name));
    copy_memory_blocks(entry.extension, info->extension, sizeof(entry.extension));
    return pfs_status(pak->queue, pak->port);
}
