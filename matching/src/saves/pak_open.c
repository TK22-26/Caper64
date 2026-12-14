#include "heap.h"
#include "room_pak.h"

char *copy_string_limit(char *destination, const char *source, u32 count);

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
    heap_fill(&D_80095B50, sizeof(D_80095B50), 0);
    D_80095BB8 = company;
    D_80095BBC = game;
    D_80095B40 = slotSize;
    D_80095B48 = count;
    D_80095B44 = (slotSize + PAK_BLOCK_SIZE - 1) & 0xFFE0;
    heap_fill(D_80095BC0, sizeof(D_80095BC0), 0);
    copy_string_limit((char *)D_80095BC0, (const char *)name, sizeof(D_80095BC0));
    heap_fill(D_80095BD0, sizeof(D_80095BD0), 0);
    copy_string_limit((char *)D_80095BD0, (const char *)extension, 1);
    if (header) {
        heap_fill(header, sizeof(*header), 0);
    }

    do {
        error = pfs_initialize(queue, &D_80095B50, 0);
        switch (error) {
        case 0:
            if (create) {
                number = pak_find_file(&used);
                if (number >= 0) {
                    error = pfs_access_file(&D_80095B50, number, 0, 0, sizeof(block), block);
                    if (error) {
                        break;
                    }
                    if (header) {
                        resource_copy_bytes(block, header, sizeof(*header));
                    }
                    D_8008FEF0 = 1;
                } else {
                    if (used < 16) {
                        error = pfs_free_bytes(&D_80095B50, &available);
                        if (!error) {
                            if ((u32)available >= D_80095B44 * D_80095B48 + sizeof(block)) {
                                result = PAK_CREATE_NOTE;
                                D_8008FEF0 = 1;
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
                D_8008FEF0 = 0;
                break;
            }
            D_8008FEF0 = 0;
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
            D_8008FEF0 = 0;
            break;
        case PAK_ID_ERROR:
            result = PAK_NOTE_ERROR;
            D_8008FEF0 = 0;
            break;
        }
    } while (error == PAK_CHANGED);
    controller_unlock_serial();
    return result;
}
