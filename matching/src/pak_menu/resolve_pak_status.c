#include "heap.h"
#include "room_pak.h"

/* Dialog choices are pointers into the game's shared label table. */
extern const char gPakRetry[], gPakRetryInsert[], gPakManage[], gPakSkipSaveLoad[];
extern const char gPakSkipSave[], gPakInsertNew[], gPakRetryNew[], gPakRepair[], gPakYes[];

s32 resolve_pak_status(s32 status, s32 write, s32 create)
{
    u8 pages[512];
    s32 result = 0;
    s32 dialog;
    const char *choice;

    if (status) {
        gPakAccessInterrupted = 1;
    }
    if (status != PAK_UNKNOWN_DEVICE) {
        gLastKnownPakOpenStatus = status;
    }
    switch (status) {
    case 0:
        result = OPEN_GAME_NOTE(write, create);
        break;
    case PAK_UNKNOWN_DEVICE:
        result = gLastKnownPakOpenStatus;
        break;
    case PAK_NO_DEVICE:
        if (show_pak_dialog(8, 1) == gPakRetryInsert) {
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
        if (choice == gPakRetry || choice == gPakInsertNew) {
            result = status;
        } else if (choice == gPakManage) {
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
        } else if (choice == gPakSkipSave) {
            result = PAK_CANCEL;
        }
        break;
    case PAK_OTHER_DEVICE:
    case PAK_UNSUPPORTED:
        if (show_pak_dialog(7, 1) == gPakRetryInsert) {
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
        if (choice == gPakRepair) {
            do {
                controller_lock_serial();
                result = pfs_initialize(controller_serial_queue(), gMenuPak, 0);
                if (status == PAK_NOTE_ERROR && result == PAK_ID_ERROR) {
                    pfs_refresh(gMenuPak);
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
                        if (choice != gPakRetry && choice != gPakInsertNew) {
                            if (choice == gPakSkipSaveLoad) {
                                result = PAK_CANCEL;
                            }
                        }
                        if (choice == gPakInsertNew) {
                            break;
                        }
                    }
                    if (result == PAK_NOTE_CHANGED) {
                        show_pak_dialog(12, 1);
                    }
                }
            } while (result == status);
        } else if (choice == gPakSkipSaveLoad) {
            result = PAK_CANCEL;
        } else if (choice == gPakRetryNew) {
            result = status;
        }
        break;
    case PAK_CREATE_NOTE:
        choice = show_pak_dialog(6, 1);
        if (choice == gPakYes) {
            heap_fill(pages, sizeof(pages), 0);
            gGameNoteHeader.magic = PAK_MAGIC;
            gGameNoteHeader.slots = PAK_SLOT_COUNT;
            gGameNoteHeader.slotSize = PAK_SLOT_BYTES;
            gGameNoteHeader.checksum = 0;
            result = pak_write_slot(&gGameNoteHeader, -1, pages);
            if (result == PAK_NOTE_CHANGED) {
                show_pak_dialog(12, 1);
            }
        } else if (choice == gPakRetryNew) {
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
