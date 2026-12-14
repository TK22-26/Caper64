#include "room_pak.h"

s32 pak_read_slot(PakHeader *header, u32 slot, void *data)
{
    u8 buffer[512];
    s32 used;
    s32 result = PAK_NOTE_ERROR;
    s32 number, error;
    MessageQueue *queue;

    if (D_8008FEF0 && slot < (u32)D_80095B48 && ((header->occupied >> slot) & 1)) {
        controller_lock_serial();
        queue = controller_serial_queue();
        error = pfs_initialize(queue, &D_80095B50, 0);
        if (!error) {
            number = pak_find_file(&used);
            if (number >= 0 &&
                !pfs_access_file(&D_80095B50, number, 0, PAK_BLOCK_SIZE + D_80095B44 * slot,
                                 D_80095B44, buffer)) {
                if (data) {
                    resource_copy_bytes(buffer, data, D_80095B40);
                }
                result = 0;
            }
        } else if (error == PAK_CHANGED && !pfs_initialize(queue, &D_80095B50, 0)) {
            result = PAK_NOTE_CHANGED;
        }
        controller_unlock_serial();
    }
    return result;
}
