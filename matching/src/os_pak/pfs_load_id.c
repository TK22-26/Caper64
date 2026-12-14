#include "common.h"
#include "sdk/pfs.h"
#include "sdk/memory.h"

s32 pfs_load_id(Pak *pak)
{
    PakId original;
    PakId repaired;
    u16 sum;
    u16 inverse;
    PakId *id;
    s32 result;

    if (pak->bank != 0) {
        result = pfs_select_bank(pak, 0);
        if (result) {
            return result;
        }
    }
    result = pfs_read_block(pak->queue, pak->port, 1, &original);
    if (result) {
        return result;
    }
    calculate_id_checksum(&sum, &inverse, (const u16 *)&original);
    id = &original;
    if (id->checksum != sum || id->inverse != inverse) {
        result = pfs_restore_id(pak, id);
        if (result == PAK_ID_ERROR) {
            result = pfs_rebuild_id(pak, id, &repaired);
            if (result) {
                return result;
            }
            id = &repaired;
        } else if (result) {
            return result;
        }
    }
    if (!(id->device & 1)) {
        result = pfs_rebuild_id(pak, id, &repaired);
        if (result) {
            return result;
        }
        id = &repaired;
        if (!(id->device & 1)) {
            return PAK_WRONG_DEVICE;
        }
    }
    copy_memory_blocks(id, pak->id, sizeof(*id));
    pak->version = id->version;
    pak->banks = id->banks;
    pak->firstPage = 2 * pak->banks + 3;
    pak->entries = 16;
    pak->table = PAK_BLOCKS_PER_PAGE;
    pak->mirror = (pak->banks + 1) * PAK_BLOCKS_PER_PAGE;
    pak->directory = pak->mirror + pak->banks * PAK_BLOCKS_PER_PAGE;
    result = pfs_read_block(pak->queue, pak->port, 7, pak->label);
    if (result) {
        return result;
    }
    return 0;
}
