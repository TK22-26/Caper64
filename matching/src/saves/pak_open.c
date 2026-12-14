#include "heap.h"
#include "room_pak.h"
#include "game_strings.h"

s32 pak_open(s32 write, s32 create, u16 company, u32 game, u8 *name, u8 *extension,
             s32 slotSize, s32 count, PakHeader *header)
{
    u8 block[PAK_BLOCK_SIZE];
    s32 used, available;
    MessageQueue *queue;
    s32 result = 0;
    s32 error, number, accessory;

    controller_lock_serial();
    queue = controller_serial_queue();
    heap_fill(&gSavePak, sizeof(gSavePak), 0);
    gPakNoteCompanyCode = company;
    gPakNoteGameCode = game;
    gPakSlotSize = slotSize;
    gPakSlotCount = count;
    gPakSlotStride = (slotSize + PAK_BLOCK_SIZE - 1) & 0xFFE0;
    heap_fill(gPakNoteName, sizeof(gPakNoteName), 0);
    copy_string_limit((char *)gPakNoteName, (const char *)name, sizeof(gPakNoteName));
    heap_fill(gPakNoteExtension, sizeof(gPakNoteExtension), 0);
    copy_string_limit((char *)gPakNoteExtension, (const char *)extension, 1);
    if (header) {
        heap_fill(header, sizeof(*header), 0);
    }

    do {
        error = pfs_initialize(queue, &gSavePak, 0);
        switch (error) {
        case 0:
            if (create) {
                number = pak_find_file(&used);
                if (number >= 0) {
                    error = pfs_access_file(&gSavePak, number, 0, 0, sizeof(block), block);
                    if (error) {
                        break;
                    }
                    if (header) {
                        resource_copy_bytes(block, header, sizeof(*header));
                    }
                    gPakSaveReady = 1;
                } else {
                    if (used < 16) {
                        error = pfs_free_bytes(&gSavePak, &available);
                        if (!error) {
                            if ((u32)available >= gPakSlotStride * gPakSlotCount + sizeof(block)) {
                                result = PAK_CREATE_NOTE;
                                gPakSaveReady = 1;
                            } else {
                                result = PAK_NO_SPACE;
                                break;
                            }
                        } else {
                            error = PAK_CHANGED;
                            break;
                        }
                    } else {
                        result = PAK_NO_ENTRIES;
                        break;
                    }
                }
            }
            break;
        case PAK_CHANGED:
            if (write) {
                result = PAK_NOTE_CHANGED;
                error = 0;
            }
            break;
        case PAK_MISSING:
            result = PAK_UNKNOWN_DEVICE;
            controller_unlock_serial();
            accessory = controller_detect_accessory(0, 0);
            controller_lock_serial();
            if (accessory == 2) {
                result = PAK_NO_DEVICE;
                gPakSaveReady = 0;
                break;
            }
            gPakSaveReady = 0;
            break;
        case PAK_TRANSFER_ERROR:
        case PAK_WRONG_DEVICE:
            controller_unlock_serial();
            accessory = controller_detect_accessory(0, 0);
            controller_lock_serial();
            switch (accessory) {
            case 1:
                result = PAK_NEEDS_REPAIR;
                break;
            case 3:
                result = PAK_OTHER_DEVICE;
                break;
            case 4:
                result = PAK_UNSUPPORTED;
                break;
            default:
                result = PAK_UNKNOWN_DEVICE;
                break;
            }
            gPakSaveReady = 0;
            break;
        case PAK_ID_ERROR:
            result = PAK_NOTE_ERROR;
            gPakSaveReady = 0;
            break;
        }
    } while (error == PAK_CHANGED);
    controller_unlock_serial();
    return result;
}
