#include "common.h"
#include "sdk/pfs.h"

s32 pfs_restore_id(Pak *pak, PakId *id)
{
    u16 addresses[4];
    u16 checksum;
    u16 inverse;
    s32 good;
    s32 i;
    s32 result;

    if (pak->bank != 0) {
        result = pfs_select_bank(pak, 0);
        if (result) {
            return result;
        }
    }
    addresses[0] = 1;
    addresses[1] = 3;
    addresses[2] = 4;
    addresses[3] = 6;
    for (good = 1; good < 4; good++) {
        result = pfs_read_block(pak->queue, pak->port, addresses[good], id);
        if (result) {
            return result;
        }
        calculate_id_checksum(&checksum, &inverse, (const u16 *)id);
        if (id->checksum == checksum && id->inverse == inverse) {
            break;
        }
    }
    if (good == 4) {
        return PAK_ID_ERROR;
    }
    for (i = 0; i < 4; i++) {
        if (i != good) {
            result = pfs_write_block(pak->queue, pak->port, addresses[i], id, 1);
            if (result) {
                return result;
            }
        }
    }
    return 0;
}
