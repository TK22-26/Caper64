#include "heap.h"
#include "room_pak.h"

/* Dialog choices are pointers into the game's shared label table. */
extern const char D_800871CC[], D_800871D4[], D_800871F4[], D_80087218[];
extern const char D_8008723C[], D_80087270[], D_8008728C[], D_800872B0[], D_800872CC[];

s32 resolve_pak_status(s32 status, s32 write, s32 create)
{
    u8 pages[512];
    s32 result = 0;
    s32 dialog;
    const char *choice;

    if (status) {
        D_80086EC8 = 1;
    }
    if (status != PAK_UNKNOWN_DEVICE) {
        D_80086ED0 = status;
    }
    switch (status) {
    case 0:
        result = OPEN_GAME_NOTE(write, create);
        break;
    case PAK_UNKNOWN_DEVICE:
        result = D_80086ED0;
        break;
    case PAK_NO_DEVICE:
        if (show_pak_dialog(8, 1) == D_800871D4) {
            result = OPEN_GAME_NOTE(write, create);
            if (result == PAK_NOTE_CHANGED) {
                show_pak_dialog(12, 1);
            }
        } else {
            result = PAK_CANCEL;
        }
        break;
    case PAK_NO_SPACE:
        dialog = 1;
        goto directory;
    case PAK_NO_ENTRIES:
        dialog = 0;
directory:
        choice = show_pak_dialog(dialog, 1);
        if (choice == D_800871CC || choice == D_80087270) {
            result = status;
        } else if (choice == D_800871F4) {
            result = OPEN_GAME_NOTE(write, create);
            switch (result) {
            case 0:
            case PAK_NO_ENTRIES:
            case PAK_CREATE_NOTE:
            case PAK_NO_SPACE:
                if (open_pak_manager(1) == 1) {
                    result = PAK_CANCEL;
                } else {
                    result = status;
                }
                break;
            }
        } else if (choice == D_8008723C) {
            result = PAK_CANCEL;
        }
        break;
    case PAK_OTHER_DEVICE:
    case PAK_UNSUPPORTED:
        if (show_pak_dialog(7, 1) == D_800871D4) {
            result = OPEN_GAME_NOTE(write, create);
            if (result == PAK_NOTE_CHANGED) {
                show_pak_dialog(12, 1);
            }
        } else {
            result = PAK_CANCEL;
        }
        break;
    case PAK_NEEDS_REPAIR:
        dialog = 5;
        goto repair;
    case PAK_NOTE_ERROR:
        dialog = 2;
repair:
        choice = show_pak_dialog(dialog, 1);
        if (choice == D_800872B0) {
            do {
                controller_lock_serial();
                result = pfs_initialize(controller_serial_queue(), D_80094E30, 0);
                if (status == PAK_NOTE_ERROR && result == PAK_ID_ERROR) {
                    pfs_refresh(D_80094E30);
                }
                controller_unlock_serial();
                if (result != PAK_CHANGED) {
                    result = OPEN_GAME_NOTE(write, 0);
                } else {
                    result = PAK_NOTE_CHANGED;
                }
                if (!result) {
                    show_pak_dialog(3, 1);
                    result = OPEN_GAME_NOTE(write, create);
                    if (result == PAK_NOTE_CHANGED) {
                        show_pak_dialog(12, 1);
                    }
                } else {
                    if (result == status) {
                        choice = show_pak_dialog(4, 1);
                        if (choice != D_800871CC && choice != D_80087270) {
                            if (choice == D_80087218) {
                                result = PAK_CANCEL;
                            }
                        }
                        if (choice == D_80087270) {
                            break;
                        }
                    }
                    if (result == PAK_NOTE_CHANGED) {
                        show_pak_dialog(12, 1);
                    }
                }
            } while (result == status);
        } else if (choice == D_80087218) {
            result = PAK_CANCEL;
        } else if (choice == D_8008728C) {
            result = status;
        }
        break;
    case PAK_CREATE_NOTE:
        choice = show_pak_dialog(6, 1);
        if (choice == D_800872CC) {
            heap_fill(pages, sizeof(pages), 0);
            D_80094E20.magic = PAK_MAGIC;
            D_80094E20.slots = PAK_SLOT_COUNT;
            D_80094E20.slotSize = PAK_SLOT_BYTES;
            D_80094E20.checksum = 0;
            result = pak_write_slot(&D_80094E20, -1, pages);
            if (result == PAK_NOTE_CHANGED) {
                show_pak_dialog(12, 1);
            }
        } else if (choice == D_8008728C) {
            result = status;
        } else {
            result = PAK_CANCEL;
        }
        break;
    case PAK_NOTE_CHANGED:
        result = status;
        break;
    }
    return result;
}
