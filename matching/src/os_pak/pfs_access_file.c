#include "common.h"
#include "sdk/pfs.h"

enum { PAK_ENTRY_WRITTEN = 2 };

#define INVALID_PAGE(pak, value)                         \
    ((value).code < (pak)->firstPage ||                  \
     (value).index.bank >= (pak)->banks ||               \
     (value).index.page == 0 ||                          \
     (value).index.page >= PAK_PAGES_PER_BANK)

static __inline__ s32 follow_page(Pak *pak, PakTable *table, u8 *bank, PakPage *page)
{
    s32 result;

    if (page->index.bank != *bank) {
        *bank = page->index.bank;
        result = pfs_access_inode(pak, table, DMA_READ, *bank);
        if (result) {
            return result;
        }
    }
    *page = table->pages[page->index.page];
    if (INVALID_PAGE(pak, *page)) {
        if (page->code == PAK_END) {
            return PAK_INVALID;
        }
        return PAK_INCONSISTENT;
    }
    return 0;
}

s32 pfs_access_file(Pak *pak, s32 number, u8 write, s32 offset, s32 size, u8 *data)
{
    PakDirectoryEntry entry;
    PakTable table;
    u8 bank;
    PakPage page;
    s32 block;
    s32 remaining;
    s32 address;
    s32 result;
    u8 *cursor;

    if (number >= pak->entries || number < 0) {
        return PAK_INVALID;
    }
    if (size <= 0 || size % PAK_BLOCK_SIZE) {
        return PAK_INVALID;
    }
    if (offset < 0 || offset % PAK_BLOCK_SIZE) {
        return PAK_INVALID;
    }
    if (!(pak->status & PAK_INITIALIZED)) {
        return PAK_INVALID;
    }
    if (pfs_check_id(pak) == PAK_CHANGED) {
        return PAK_CHANGED;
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
    if (INVALID_PAGE(pak, entry.first)) {
        if (entry.first.code == PAK_END) {
            return PAK_INVALID;
        }
        return PAK_INCONSISTENT;
    }
    if (write == DMA_READ && !(entry.status & PAK_ENTRY_WRITTEN)) {
        return PAK_BAD_DATA;
    }

    /* Follow the file chain to the first block in the requested range. */
    bank = 0xFF;
    block = offset / PAK_BLOCK_SIZE;
    page.code = entry.first.code;
    while (block >= PAK_BLOCKS_PER_PAGE) {
        result = follow_page(pak, &table, &bank, &page);
        block -= PAK_BLOCKS_PER_PAGE;
        if (result) {
            goto transfer_failed;
        }
    }
    remaining = size / PAK_BLOCK_SIZE;
    cursor = data;
    while (remaining > 0) {
        if (block == PAK_BLOCKS_PER_PAGE) {
            result = follow_page(pak, &table, &bank, &page);
            block = 0;
            if (result) {
                goto transfer_failed;
            }
        }
        if (pak->bank != page.index.bank) {
            result = pfs_select_bank(pak, page.index.bank);
            if (result) {
                return result;
            }
        }
        address = page.index.page * PAK_BLOCKS_PER_PAGE + block;
        if (write == DMA_READ) {
            result = pfs_read_block(pak->queue, pak->port, address, cursor);
        } else {
            result = pfs_write_block(pak->queue, pak->port, address, cursor, 0);
        }
        cursor += PAK_BLOCK_SIZE;
        if (result) {
            goto transfer_failed;
        }
        remaining--;
        block++;
    }

    /* Commit the directory flag only after every data block succeeds. */
    if (write == DMA_WRITE && !(entry.status & PAK_ENTRY_WRITTEN)) {
        entry.status |= PAK_ENTRY_WRITTEN;
        if (pak->bank) {
            result = pfs_select_bank(pak, 0);
            if (result) {
                return result;
            }
        }
        result = pfs_write_block(pak->queue, pak->port, pak->directory + number, &entry, 0);
        if (result) {
            return result;
        }
    }
    goto status;

transfer_failed:
    return result;

status:
    return pfs_status(pak->queue, pak->port);
}
