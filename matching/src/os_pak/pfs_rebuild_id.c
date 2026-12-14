#include "common.h"
#include "sdk/pfs.h"
#include "sdk/timers.h"

s32 pfs_rebuild_id(Pak *pak, PakId *original, PakId *result)
{
    u8 test[PAK_BLOCK_SIZE];
    u8 readback[PAK_BLOCK_SIZE];
    u16 addresses[4];
    s32 i;
    s32 bank;
    u16 device;
    s32 error;

    result->repaired = 0xFFFFFFFF;
    result->random = read_count();
    result->serial[0] = original->serial[0];
    result->serial[1] = original->serial[1];
    bank = 0;
    if (pak->bank) {
        PAK_TRY(pfs_select_bank(pak, 0));
    }

    do {
        PAK_TRY(pfs_select_bank(pak, bank));
        PAK_TRY(pfs_read_block(pak->queue, pak->port, 0, test));
        test[0] = 0x80 | bank;
        for (i = 1; i < PAK_BLOCK_SIZE; i++) {
            test[i] = ~test[i];
        }
        PAK_TRY(pfs_write_block(pak->queue, pak->port, 0, test, 0));
        PAK_TRY(pfs_read_block(pak->queue, pak->port, 0, readback));
        for (i = 0; i < PAK_BLOCK_SIZE; i++) {
            if (readback[i] != test[i]) {
                break;
            }
        }
        if (i != PAK_BLOCK_SIZE) {
            break;
        }
        if (bank > 0) {
            PAK_TRY(pfs_select_bank(pak, 0));
            PAK_TRY(pfs_read_block(pak->queue, pak->port, 0, test));
            if (test[0] != 0x80) {
                break;
            }
        }
    } while (++bank < 62);
    if (pak->bank) {
        PAK_TRY(pfs_select_bank(pak, 0));
    }
    device = bank > 0;
    result->device = (original->device & 0xFFFE) | device;
    result->banks = bank;
    result->version = original->version;
    calculate_id_checksum(&result->checksum, &result->inverse, (const u16 *)result);
    addresses[0] = 1;
    addresses[1] = 3;
    addresses[2] = 4;
    addresses[3] = 6;
    for (i = 0; i < 4; i++) {
        PAK_TRY(pfs_write_block(pak->queue, pak->port, addresses[i], result, 1));
    }
    error = pfs_read_block(pak->queue, pak->port, 1, test);
    if (error) {
        return error;
    }
    for (i = 0; i < PAK_BLOCK_SIZE; i++) {
        if (test[i] != ((u8 *)result)[i]) {
            return PAK_WRONG_DEVICE;
        }
    }
    return 0;
}
