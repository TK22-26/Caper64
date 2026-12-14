#include "room_pak.h"
#include "episode_save.h"

/* Dialog captions stay in the cartridge's text pool. The menu copies them,
 * including the terminator, to its shared word-aligned caption buffer. */
extern u32 D_8008717C[];
extern const u32 D_80093720[], D_80093738[], D_80093764[], D_80093784[];
extern const char D_800872CC[], D_80093758[];
extern char D_80095558[];
extern s32 D_80086E9C;
extern s32 D_80095288, D_8009528C, D_80095290;
extern s32 D_800B327C, D_800BB004, D_800BB0B4, D_800BB0E8, D_800BFB88, D_800BBB0C;

s32 pfs_delete_file(Pak *pak, u16 company, u32 game, const u8 *name, const u8 *extension);
s32 music_count_handle(s32 handle);
s32 music_start_song(void *song);

enum {
    PAGE_CLOSE, PAGE_DIRECTORY, PAGE_NOTICE, PAGE_TITLE, PAGE_MAIN, PAGE_PAUSE,
    PAGE_LOAD, PAGE_SAVE, PAGE_AUDIO, PAGE_CONTROLS
};

#define PARENT_PAGE() (D_80086EC0 == 1 ? PAGE_MAIN : PAGE_PAUSE)
#define SELECT_SOUND() play_sound_effect(NULL, 0xD1, 0, 4096)
#define BACK_SOUND() play_sound_effect(NULL, 0xD2, 0, 4096)

#define SET_HEADER() { \
    D_80094E20.magic = PAK_MAGIC; \
    D_80094E20.slots = PAK_SLOT_COUNT; \
    D_80094E20.slotSize = PAK_SLOT_BYTES; \
    D_80094E20.checksum = 0; \
}

#define RESTORE_VOLUME() { \
    D_80086EDC = D_80095288; \
    D_80086EE0 = D_8009528C; \
    music_set_master_volume(2, D_80086EE0 * 327); \
    music_set_master_volume(1, D_80086EDC * 327); \
}

s32 handle_menu_action(s32 action)
{
    u32 preview[128];
    s32 page = D_80086EBC;
    PakOption *option;
    /* Both file menus set status in the access check before dispatching a
     * slot action. If the Pak changes, a skipped read keeps that status. */
    s32 status, slot, chapter;
    const char *choice;
    u32 minutes, hours, wholeHourMinutes;
    u8 *save;

    switch (page) {
    case PAGE_DIRECTORY:
        switch (action) {
        case MENU_TICK:
            if (poll_pak_status()) {
                if (request_pak_access(3) == PAK_CANCEL) {
                    D_8009527C = 1;
                    page = PAGE_CLOSE;
                } else if (D_80086EA8) {
                    page = PAGE_CLOSE;
                } else {
                    refresh_pak_directory();
                }
            }
            break;
        case MENU_MOVE:
            break;
        case MENU_START:
            page = PAGE_CLOSE;
            break;
        case MENU_BACK:
            page = PAGE_CLOSE;
            break;
        case 4: case 5: case 6: case 7:
        case 8: case 9: case 10: case 11:
        case 12: case 13: case 14: case 15:
        case 16: case 17: case 18: case 19:
            option = visible_pak_option(action);
            if (option) {
                D_80086EC8 = 0;
                __builtin_memcpy(D_8008717C, D_80093720, 23);
                SELECT_SOUND();
                choice = show_pak_dialog(10, 1);
                action = request_pak_access(7);
                if (!action && !D_80086EC8) {
                    if (choice == D_800872CC) {
                        controller_lock_serial();
                        status = pfs_delete_file(D_80094E30,
                                                 D_80094E98[option->value].company,
                                                 D_80094E98[option->value].game,
                                                 D_80094E98[option->value].name,
                                                 D_80094E98[option->value].extension);
                        controller_unlock_serial();
                        if (!status) {
                            SELECT_SOUND();
                            refresh_pak_directory();
                        } else {
                            BACK_SOUND();
                        }
                    } else {
                        BACK_SOUND();
                    }
                } else {
                    BACK_SOUND();
                    page = PAGE_CLOSE;
                    if (action == PAK_CANCEL) {
                        D_8009527C = 1;
                    }
                }
            }
            break;
        default:
            page = PAGE_CLOSE;
            break;
        }
        break;
    case PAGE_NOTICE:
        switch (action) {
        case MENU_TICK:
            break;
        case MENU_MOVE:
            break;
        case MENU_START:
            break;
        case MENU_BACK:
            break;
        case 47:
            page = PAGE_TITLE;
            SELECT_SOUND();
            break;
        }
        break;
    case PAGE_TITLE:
        switch (action) {
        case MENU_TICK:
            break;
        case MENU_MOVE:
            break;
        case MENU_START:
            break;
        case MENU_BACK:
            break;
        case 44:
            page = PAGE_MAIN;
            SELECT_SOUND();
            break;
        case 45:
            SELECT_SOUND();
            D_800B327C = 1;
            page = PAGE_CLOSE;
            break;
        }
        break;
    case PAGE_MAIN:
        switch (action) {
        default:
        case MENU_START:
            page = PAGE_TITLE;
            BACK_SOUND();
            break;
        case MENU_TICK:
            break;
        case MENU_MOVE:
            option = visible_pak_option(62);
            if (option) {
                option->timer = 0x80000000;
            }
            break;
        case MENU_BACK:
            page = PAGE_TITLE;
            BACK_SOUND();
            break;
        case 57:
            if (!require_pak_save()) {
                page = PAGE_LOAD;
                SELECT_SOUND();
            } else {
                BACK_SOUND();
            }
            break;
        case 58:
            SELECT_SOUND();
            D_80095288 = D_80086EDC;
            D_8009528C = D_80086EE0;
            page = PAGE_AUDIO;
            break;
        case 59:
            page = PAGE_CONTROLS + D_80086ED8;
            SELECT_SOUND();
            D_80095290 = D_80086ED8;
            break;
        case 60:
            D_800BB004 = 1;
            page = PAGE_CLOSE;
            SELECT_SOUND();
            break;
        }
        break;
    case PAGE_PAUSE:
        switch (action) {
        default:
        case MENU_START:
            page = PAGE_CLOSE;
            BACK_SOUND();
            break;
        case MENU_TICK:
            break;
        case MENU_MOVE:
            option = visible_pak_option(62);
            if (option) {
                option->timer = 0x80000000;
            }
            break;
        case MENU_BACK:
            page = PAGE_CLOSE;
            BACK_SOUND();
            break;
        case 57:
            if (!request_pak_access(4)) {
                page = PAGE_SAVE;
                SELECT_SOUND();
            } else {
                SELECT_SOUND();
            }
            break;
        case 58:
            SELECT_SOUND();
            D_80095288 = D_80086EDC;
            D_8009528C = D_80086EE0;
            page = PAGE_AUDIO;
            break;
        case 59:
            page = PAGE_CONTROLS + D_80086ED8;
            SELECT_SOUND();
            D_80095290 = D_80086ED8;
            break;
        case 60:
            D_800BB004 = 1;
            page = PAGE_CLOSE;
            SELECT_SOUND();
            break;
        case 61:
            SELECT_SOUND();
            __builtin_memcpy(D_8008717C, D_80093738, 31);
            if (show_pak_dialog(10, 0) == D_800872CC) {
                SELECT_SOUND();
                D_800BB0B4 = 0;
                D_800BFB88 = 1;
                D_800BBB0C = 1;
                D_800BB0E8 = 1;
                page = PAGE_CLOSE;
            } else {
                BACK_SOUND();
            }
            break;
        }
        break;
    case PAGE_SAVE:
        /* Even choices load a file. Each adjacent odd choice writes that slot. */
        D_80086EC8 = 0;
        if (action <= 89) {
            if (action >= 84) {
                status = request_pak_access(4);
                if (status) {
                    action = status == PAK_CANCEL ? MENU_BACK : MENU_MOVE;
                }
            }
        }
        SET_HEADER();
        switch (action) {
        case MENU_START:
        default:
            page = PAGE_CLOSE;
            BACK_SOUND();
            break;
        case MENU_BACK:
            page = PAGE_PAUSE;
            BACK_SOUND();
            break;
        case MENU_TICK:
            if (!poll_pak_status()) {
                break;
            }
            if (request_pak_access(4) == PAK_CANCEL) {
                page = PAGE_PAUSE;
                break;
            }
            initialize_pak_status();
            /* Fall through - refresh the highlighted file. */
        case MENU_MOVE:
            slot = -1;
            action = selected_pak_option();
            switch (action) {
            case 84: case 85:
                if (D_80094E20.occupied & 1) {
                    slot = 1;
                }
                break;
            case 86: case 87:
                if (D_80094E20.occupied & 2) {
                    slot = 2;
                }
                break;
            case 88: case 89:
                if (D_80094E20.occupied & 4) {
                    slot = 3;
                }
                break;
            }
            status = pak_read_slot(&D_80094E20, slot - 1, preview);
            chapter = -1;
            if (!status) {
                chapter = preview[0];
                minutes = preview[1] / 60;
                hours = minutes / 60;
                wholeHourMinutes = hours * 60;
                minutes -= wholeHourMinutes;
                format_to_string(D_80095558, D_80093758, hours, minutes);
            } else {
                D_80095558[0] = 0;
            }
            for (action = 90; action < 94; action++) {
                option = visible_pak_option(action);
                if (option) {
                    if (action - 90 == chapter) {
                        option->highlighted = 1;
                    } else {
                        option->highlighted = 0;
                    }
                }
            }
            break;
        case 84:
            slot = 0;
            goto confirm_load;
        case 86:
            slot = 1;
            goto confirm_load;
        case 88:
            slot = 2;
confirm_load:
            if (!D_80086EC8 && !pak_read_slot(&D_80094E20, slot, D_800C09A0)) {
                SELECT_SOUND();
                __builtin_memcpy(D_8008717C, D_80093764, 31);
                if (!D_80086EC8 && show_pak_dialog(10, 1) == D_800872CC) {
                    if (!D_80086EC8 && !(status = pak_read_slot(&D_80094E20, slot, D_800C09A0))) {
                        page = PAGE_CLOSE;
                        read_save_episode();
                        D_800BB0B4 = 1;
                        D_800BFB88 = 1;
                        D_800BBB0C = 1;
                        SELECT_SOUND();
                    } else {
                        BACK_SOUND();
                        if (status != PAK_NOTE_CHANGED) {
                            if (request_pak_access(0) == PAK_CANCEL) {
                                page = PAGE_PAUSE;
                            }
                        } else {
                            show_pak_dialog(14, 1);
                            BACK_SOUND();
                        }
                    }
                } else {
                    BACK_SOUND();
                }
            } else {
                BACK_SOUND();
                request_pak_access(0);
            }
            break;
        case 85:
            slot = 0;
            goto save_file;
        case 87:
            slot = 1;
            goto save_file;
        case 89:
            slot = 2;
save_file:
            status = pak_read_slot(&D_80094E20, slot, D_800C09A0);
            if (!status) {
                SELECT_SOUND();
            }
            __builtin_memcpy(D_8008717C, D_80093784, 46);
            if (!D_80086EC8 && (status || show_pak_dialog(10, 1) == D_800872CC)) {
                save = pack_episode_save();
                if (!D_80086EC8 && !(status = pak_write_slot(&D_80094E20, slot, save))) {
                    SELECT_SOUND();
                    page = PAGE_PAUSE;
                } else {
                    BACK_SOUND();
                    if (status != PAK_NOTE_CHANGED) {
                        if (request_pak_access(0) == PAK_CANCEL) {
                            page = PAGE_PAUSE;
                        }
                    } else {
                        show_pak_dialog(13, 1);
                        BACK_SOUND();
                    }
                }
            } else {
                BACK_SOUND();
            }
            break;
        }
        break;
    case PAGE_LOAD:
        /* The title menu exposes only the three load choices. */
        D_80086EC8 = 0;
        switch (action) {
        case 84: case 86: case 88:
            status = require_pak_save();
            if (status) {
                action = status == PAK_CANCEL ? MENU_BACK : MENU_MOVE;
            }
            break;
        }
        SET_HEADER();
        switch (action) {
        case MENU_START:
            break;
        case MENU_BACK:
            page = PAGE_MAIN;
            BACK_SOUND();
            break;
        case MENU_TICK:
            if (!poll_pak_status()) {
                break;
            }
            if (require_pak_save() == PAK_CANCEL) {
                page = PAGE_MAIN;
                break;
            }
            initialize_pak_status();
            /* Fall through - refresh the highlighted file. */
        case MENU_MOVE:
            slot = -1;
            action = selected_pak_option();
            switch (action) {
            case 84:
                if (D_80094E20.occupied & 1) {
                    slot = 1;
                }
                break;
            case 86:
                if (D_80094E20.occupied & 2) {
                    slot = 2;
                }
                break;
            case 88:
                if (D_80094E20.occupied & 4) {
                    slot = 3;
                }
                break;
            }
            status = pak_read_slot(&D_80094E20, slot - 1, preview);
            chapter = -1;
            if (!status) {
                chapter = preview[0];
                minutes = preview[1] / 60;
                hours = minutes / 60;
                wholeHourMinutes = hours * 60;
                minutes -= wholeHourMinutes;
                format_to_string(D_80095558, D_80093758, hours, minutes);
            } else {
                D_80095558[0] = 0;
            }
            for (action = 90; action < 94; action++) {
                option = visible_pak_option(action);
                if (option) {
                    if (action - 90 == chapter) {
                        option->highlighted = 1;
                    } else {
                        option->highlighted = 0;
                    }
                }
            }
            break;
        case 84:
            slot = 0;
            goto load_file;
        case 86:
            slot = 1;
            goto load_file;
        case 88:
            slot = 2;
load_file:
            if (!D_80086EC8 && !(status = pak_read_slot(&D_80094E20, slot, D_800C09A0))) {
                page = PAGE_CLOSE;
                read_save_episode();
                D_800BB0B4 = 1;
                D_800BFB88 = 1;
                D_800BBB0C = 1;
                SELECT_SOUND();
            } else {
                BACK_SOUND();
                if (status != PAK_NOTE_CHANGED) {
                    if (request_pak_access(0) == PAK_CANCEL) {
                        page = PAGE_MAIN;
                    }
                } else {
                    show_pak_dialog(14, 1);
                    BACK_SOUND();
                }
            }
            break;
        }
        break;
    case PAGE_AUDIO:
        switch (action) {
        default:
        case MENU_TICK:
            break;
        case MENU_MOVE:
            break;
        case MENU_START:
            if (D_80086EC0 != 1) {
                RESTORE_VOLUME();
                page = PAGE_CLOSE;
                BACK_SOUND();
            }
            break;
        case MENU_BACK:
            RESTORE_VOLUME();
            /* Fall through - return to the parent page. */
        case 76:
        case 77:
            page = PARENT_PAGE();
            BACK_SOUND();
            break;
        case (s32)0x8000004C:
            D_80086EE0 = pak_option_value(76);
            music_set_master_volume(2, D_80086EE0 * 327);
            if (D_80086EA4 && !music_count_handle(D_80086EA0)) {
                D_80086EA0 = music_start_song(D_80086EA4);
            }
            break;
        case (s32)0x8000004D:
            D_80086EDC = pak_option_value(77);
            music_set_master_volume(1, D_80086EDC * 327);
            if (!music_count_handle(D_80086E9C)) {
                D_80086E9C = play_sound_effect(NULL, 0x72, 0, 4096);
            }
            break;
        }
        break;
    case PAGE_CONTROLS:
    case PAGE_CONTROLS + 1:
        switch (action) {
        default:
        case MENU_START:
            if (D_80086EC0 != 1) {
                page = PAGE_CLOSE;
                D_80086ED8 = D_80095290;
                BACK_SOUND();
            }
            break;
        case MENU_BACK:
            D_80086ED8 = D_80095290;
            page = PARENT_PAGE();
            BACK_SOUND();
            break;
        case MENU_TICK:
            break;
        case MENU_MOVE:
            action = selected_pak_option();
            switch (action) {
            case 107:
                break;
            case 108:
                if (++D_80086ED8 >= 2) {
                    D_80086ED8 = 0;
                }
                clear_pak_selection();
                page = PAGE_CONTROLS + D_80086ED8;
                break;
            case 109:
                if (--D_80086ED8 < 0) {
                    D_80086ED8 = 1;
                }
                clear_pak_selection();
                page = PAGE_CONTROLS + D_80086ED8;
                break;
            }
            break;
        case 107: case 108: case 109:
            page = PARENT_PAGE();
            SELECT_SOUND();
            break;
        }
        break;
    default:
        page = PAGE_CLOSE;
        break;
    }
    return page;
}
