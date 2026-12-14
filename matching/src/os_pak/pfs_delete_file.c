#include "common.h"
#include "sdk/pfs.h"

void clear_bytes(void *buffer, s32 count);

s32 pfs_delete_file(Pak *pak, u16 company, u32 game, const u8 *name, const u8 *extension)
{
    PakTable table;
    PakDirectoryEntry entry;
    s32 number;
    PakPage next;
    u8 bank;
    u8 page;

    if (!company || !game) {
        return PAK_INVALID;
    }
    PAK_TRY(pfs_find_file(pak, company, game, name, extension, &number));
    if (pak->bank) {
        PAK_TRY(pfs_select_bank(pak, 0));
    }
    PAK_TRY(pfs_read_block(pak->queue, pak->port, pak->directory + number, &entry));
    bank = entry.first.index.bank;
    page = entry.first.index.page;
    while (bank < pak->banks) {
        PAK_TRY(pfs_access_inode(pak, &table, DMA_READ, bank));
        PAK_TRY(pfs_release_pages(pak, &table, page, bank, &next));
        PAK_TRY(pfs_access_inode(pak, &table, DMA_WRITE, bank));
        if (next.code == PAK_END) {
            break;
        }
        bank = next.index.bank;
        page = next.index.page;
    }
    if (bank >= pak->banks) {
        return PAK_INCONSISTENT;
    }
    clear_bytes(&entry, sizeof(entry));
    return pfs_write_block(pak->queue, pak->port, pak->directory + number, &entry, 0);
}
