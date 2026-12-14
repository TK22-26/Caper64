#include "common.h"
#include "sdk/pfs.h"

s32 pfs_id_checksum(const u16 *id, u16 *sum, u16 *inverse)
{
    calculate_id_checksum(sum, inverse, id);
    return 0;
}
