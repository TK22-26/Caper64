#include "common.h"
#include "sdk/pfs.h"
#include "sdk/memory.h"

s32 pfs_initialize(MessageQueue *queue, Pak *pak, s32 port)
{
    PakId original;
    PakId repaired;
    u16 sum;
    u16 inverse;
    PakId *id;
    s32 result;

    acquire_serial_lock();
    result = pfs_status(queue, port);
    release_serial_lock();
    if (result) {
        return result;
    }
    pak->queue = queue;
    pak->port = port;
    pak->status = 0;
    result = pfs_probe_writable(pak);
    if (result) {
        return result;
    }
    result = pfs_select_bank(pak, 0);
    if (result) {
        return result;
    }
    result = pfs_read_block(pak->queue, pak->port, 1, &original);
    if (result) {
        return result;
    }
    pfs_id_checksum((const u16 *)&original, &sum, &inverse);
    id = &original;
    if (id->checksum != sum || id->inverse != inverse) {
        result = pfs_restore_id(pak, id);
        if (result) {
            pak->status |= PAK_INVALID_ID;
            return result;
        }
    }
    if (!(id->device & 1)) {
        result = pfs_rebuild_id(pak, id, &repaired);
        if (result) {
            if (result == PAK_ID_ERROR) {
                pak->status |= PAK_INVALID_ID;
            }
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
    result = pfs_check_files(pak);
    pak->status |= PAK_INITIALIZED;
    return result;
}
