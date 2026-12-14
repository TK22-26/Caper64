#include "common.h"
#include "sdk/pfs.h"

s32 pfs_find_file(Pak *pak, u16 company, u32 game, const u8 *name,
                  const u8 *extension, s32 *number)
{
    PakDirectoryEntry entry;
    s32 i;
    s32 j;
    s32 mismatch;
    s32 result;

    if (!(pak->status & PAK_INITIALIZED)) {
        return PAK_INVALID;
    }
    result = pfs_check_id(pak);
    if (result) {
        return result;
    }
    for (i = 0; i < pak->entries; i++) {
        result = pfs_read_block(pak->queue, pak->port, pak->directory + i, &entry);
        if (result) {
            return result;
        }
        result = pfs_status(pak->queue, pak->port);
        if (result) {
            return result;
        }
        if (entry.company == company && entry.game == game) {
            mismatch = 0;
            if (name) {
                for (j = 0; j < 16; j++) {
                    if (entry.name[j] != name[j]) {
                        mismatch = 1;
                        break;
                    }
                }
            }
            if (extension && !mismatch) {
                for (j = 0; j < 4; j++) {
                    if (entry.extension[j] != extension[j]) {
                        mismatch = 1;
                        break;
                    }
                }
            }
            if (!mismatch) {
                *number = i;
                return result;
            }
        }
    }
    *number = -1;
    return PAK_INVALID;
}
