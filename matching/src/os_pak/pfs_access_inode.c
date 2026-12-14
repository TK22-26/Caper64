#include "common.h"
#include "sdk/pfs.h"
#include "sdk/memory.h"

extern s32 gInodeCachePort;
extern PakTable gInodeCacheTable;

static __inline__ u16 table_checksum(const PakTable *table, s32 first)
{
    s32 count = sizeof(PakPage) * (PAK_PAGES_PER_BANK - first);
    u32 sum = 0;
    const u8 *bytes = (const u8 *)(first * sizeof(PakPage) + (u32)table);
    s32 i;

    for (i = 0; i < count; i++) {
        sum += *bytes++;
    }
    return sum;
}

s32 pfs_access_inode(Pak *pak, PakTable *table, u8 write, u8 bank)
{
    s32 result;
    s32 first;
    s32 i;
    u8 *data;

    if (write == DMA_READ && bank == gInodeCacheBank && pak->port == gInodeCachePort) {
        copy_memory_blocks(&gInodeCacheTable, table, sizeof(*table));
        return 0;
    }
    if (pak->bank != 0) {
        result = pfs_select_bank(pak, 0);
        if (result) {
            return result;
        }
    }
    first = bank ? 1 : pak->firstPage;
    if (write == DMA_WRITE) {
        table->pages[0].index.page = (u8)table_checksum(table, first);
    }
    for (i = 0; i < PAK_BLOCKS_PER_PAGE; i++) {
        data = (u8 *)table + i * PAK_BLOCK_SIZE;
        if (write == DMA_WRITE) {
            pfs_write_block(pak->queue, pak->port,
                            pak->table + bank * PAK_BLOCKS_PER_PAGE + i, data, 0);
            result = pfs_write_block(pak->queue, pak->port,
                                     pak->mirror + bank * PAK_BLOCKS_PER_PAGE + i, data, 0);
        } else {
            result = pfs_read_block(pak->queue, pak->port,
                                    pak->table + bank * PAK_BLOCKS_PER_PAGE + i, data);
        }
        if (result) {
            return result;
        }
    }
    if (write == DMA_READ && (u8)table_checksum(table, first) != table->pages[0].index.page) {
        for (i = 0; i < PAK_BLOCKS_PER_PAGE; i++) {
            data = (u8 *)table + i * PAK_BLOCK_SIZE;
            pfs_read_block(pak->queue, pak->port,
                           pak->mirror + bank * PAK_BLOCKS_PER_PAGE + i, data);
        }
        if ((u8)table_checksum(table, first) != table->pages[0].index.page) {
            return PAK_INCONSISTENT;
        }
        for (i = 0; i < PAK_BLOCKS_PER_PAGE; i++) {
            data = (u8 *)table + i * PAK_BLOCK_SIZE;
            pfs_write_block(pak->queue, pak->port,
                            pak->table + bank * PAK_BLOCKS_PER_PAGE + i, data, 0);
        }
    }
    gInodeCacheBank = bank;
    copy_memory_blocks(table, &gInodeCacheTable, sizeof(*table));
    gInodeCachePort = pak->port;
    return 0;
}
