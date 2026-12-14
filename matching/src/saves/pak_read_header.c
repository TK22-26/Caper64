#include "room_pak.h"

s32 pak_read_header(PakHeader *header)
{
    u8 block[PAK_BLOCK_SIZE];
    s32 used;
    s32 result = PAK_NOTE_ERROR;
    s32 number;

    if (D_8008FEF0) {
        controller_lock_serial();
        number = pak_find_file(&used);
        if (number >= 0 && !pfs_access_file(&D_80095B50, number, 0, 0, sizeof(block), block)) {
            result = 0;
            if (header) {
                resource_copy_bytes(block, header, sizeof(*header));
                if (header->magic != PAK_MAGIC) {
                    result = PAK_NOTE_ERROR;
                }
            }
        }
        controller_unlock_serial();
    }
    return result;
}
