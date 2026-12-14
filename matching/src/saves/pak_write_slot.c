#include "heap.h"
#include "room_pak.h"

s32 pak_write_slot(PakHeader *header, s32 slot, void *data)
{
    u8 buffer[512];
    s32 used, number;
    s32 result = PAK_NOTE_ERROR;
    s32 error;
    MessageQueue *queue;

    if (gPakSaveReady && slot < gPakSlotCount && header && data &&
        header->slotSize == gPakSlotSize && header->slots == gPakSlotCount) {
        controller_lock_serial();
        queue = controller_serial_queue();
        error = pfs_initialize(queue, &gSavePak, 0);
        if (!error) {
            number = pak_find_file(&used);
            if (number < 0) {
                if (pfs_allocate_file(&gSavePak, gPakNoteCompanyCode, gPakNoteGameCode,
                                      gPakNoteName, gPakNoteExtension,
                                      gPakSlotStride * gPakSlotCount + PAK_BLOCK_SIZE, &number)) {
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
                if (!pfs_access_file(&gSavePak, number, 1, 0, PAK_BLOCK_SIZE, buffer)) {
                    heap_fill(buffer, sizeof(buffer), 0);
                    resource_copy_bytes(data, buffer, gPakSlotSize);
                    if (!pfs_access_file(&gSavePak, number, 1, gPakSlotStride * slot + PAK_BLOCK_SIZE,
                                         gPakSlotStride, buffer)) {
                        result = 0;
                    }
                }
            }
        } else if (error == PAK_CHANGED && !pfs_initialize(queue, &gSavePak, 0)) {
            result = PAK_NOTE_CHANGED;
        }
        controller_unlock_serial();
    }
    return result;
}
