#include "heap.h"
#include "room_pak.h"

s32 pak_write_slot(PakHeader *header, s32 slot, void *data)
{
    u8 buffer[512];
    s32 used, number;
    s32 result = PAK_NOTE_ERROR;
    s32 error;
    MessageQueue *queue;

    if (D_8008FEF0 && slot < D_80095B48 && header && data &&
        header->slotSize == D_80095B40 && header->slots == D_80095B48) {
        controller_lock_serial();
        queue = controller_serial_queue();
        error = pfs_initialize(queue, &D_80095B50, 0);
        if (!error) {
            number = pak_find_file(&used);
            if (number < 0) {
                if (pfs_allocate_file(&D_80095B50, D_80095BB8, D_80095BBC,
                                      D_80095BC0, D_80095BD0,
                                      D_80095B44 * D_80095B48 + PAK_BLOCK_SIZE, &number)) {
                    number = -1;
                }
            }
            if (number >= 0) {
                /* Slot -1 initializes an empty file. Retail still issues the final slot write. */
                if (slot >= 0) {
                    header->occupied |= 1 << slot;
                } else {
                    header->occupied = 0;
                }
                header->magic = PAK_MAGIC;
                heap_fill(buffer, PAK_BLOCK_SIZE, 0);
                resource_copy_bytes(header, buffer, sizeof(*header));
                if (!pfs_access_file(&D_80095B50, number, 1, 0, PAK_BLOCK_SIZE, buffer)) {
                    heap_fill(buffer, sizeof(buffer), 0);
                    resource_copy_bytes(data, buffer, D_80095B40);
                    if (!pfs_access_file(&D_80095B50, number, 1, D_80095B44 * slot + PAK_BLOCK_SIZE,
                                         D_80095B44, buffer)) {
                        result = 0;
                    }
                }
            }
        } else if (error == PAK_CHANGED && !pfs_initialize(queue, &D_80095B50, 0)) {
            result = PAK_NOTE_CHANGED;
        }
        controller_unlock_serial();
    }
    return result;
}
