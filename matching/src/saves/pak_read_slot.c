#include "room_pak.h"
#include "heap.h"

s32 pak_read_slot(PakHeader *header, u32 slot, void *data)
{
    u8 buffer[512];
    s32 used;
    s32 result = PAK_NOTE_ERROR;
    s32 number, error;
    MessageQueue *queue;

    if (gPakSaveReady && slot < (u32)gPakSlotCount && ((header->occupied >> slot) & 1)) {
        controller_lock_serial();
        queue = controller_serial_queue();
        error = pfs_initialize(queue, &gSavePak, 0);
        if (!error) {
            number = pak_find_file(&used);
            if (number >= 0 &&
                !pfs_access_file(&gSavePak, number, 0, PAK_BLOCK_SIZE + gPakSlotStride * slot,
                                 gPakSlotStride, buffer)) {
                if (data) {
                    resource_copy_bytes(buffer, data, gPakSlotSize);
                }
                result = 0;
            }
        } else if (error == PAK_CHANGED && !pfs_initialize(queue, &gSavePak, 0)) {
            result = PAK_NOTE_CHANGED;
        }
        controller_unlock_serial();
    }
    return result;
}
