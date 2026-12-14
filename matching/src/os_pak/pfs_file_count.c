#include "common.h"
#include "sdk/pfs.h"

s32 pfs_file_count(Pak *pak, s32 *capacity, s32 *used)
{
    PakDirectoryEntry entry;
    s32 count = 0;
    s32 i;

    if (!(pak->status & PAK_INITIALIZED)) {
        return PAK_INVALID;
    }
    PAK_TRY(pfs_check_id(pak));
    if (pak->bank != 0) {
        PAK_TRY(pfs_select_bank(pak, 0));
    }
    for (i = 0; i < pak->entries; i++) {
        PAK_TRY(pfs_read_block(pak->queue, pak->port, pak->directory + i, &entry));
        if (entry.company && entry.game) {
            count++;
        }
    }
    *used = count;
    *capacity = pak->entries;
    return pfs_status(pak->queue, pak->port);
}
