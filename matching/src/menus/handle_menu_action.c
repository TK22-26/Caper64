#include "room_pak.h"
#include "episode_save.h"
#include "game_strings.h"
#include "sequence/playback.h"

/* Dialog captions stay in the cartridge's text pool. The menu copies them,
 * including the terminator, to its shared word-aligned caption buffer. */
extern u32 gPakConfirmationCaption[];
extern const u32 gDeleteNotePrompt[], gQuitGamePrompt[], gLoadGamePrompt[], gOverwriteGamePrompt[];
extern const char gPakYes[], gSavePreviewTimeFormat[];
extern char gSavePreviewTimeText[];
extern s32 gMenuPreviewEffectHandle;
extern s32 gPreviousEffectsVolume, gPreviousMusicVolume, gPreviousControlStyle;
extern s32 gNewGameRequested, gCreditsRequested, gLoadSaveRequested, gReturnToTitle, gExitRoom, gExitEpisode;

enum {
    PAGE_CLOSE, PAGE_DIRECTORY, PAGE_NOTICE, PAGE_TITLE, PAGE_MAIN, PAGE_PAUSE,
    PAGE_LOAD, PAGE_SAVE, PAGE_AUDIO, PAGE_CONTROLS
};

#define PARENT_PAGE() (gMenuMode == 1 ? PAGE_MAIN : PAGE_PAUSE)
#define SELECT_SOUND() play_sound_effect(NULL, 0xD1, 0, 4096)
#define BACK_SOUND() play_sound_effect(NULL, 0xD2, 0, 4096)

#define SET_HEADER() { \
    gGameNoteHeader.magic = PAK_MAGIC; \
    gGameNoteHeader.slots = PAK_SLOT_COUNT; \
    gGameNoteHeader.slotSize = PAK_SLOT_BYTES; \
    gGameNoteHeader.checksum = 0; \
}

#define RESTORE_VOLUME() { \
    gEffectsVolume = gPreviousEffectsVolume; \
    gMusicVolume = gPreviousMusicVolume; \
    music_set_master_volume(2, gMusicVolume * 327); \
    music_set_master_volume(1, gEffectsVolume * 327); \
}

s32 handle_menu_action(s32 action)
{
    u32 preview[128];
    s32 page = gMenuPage;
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
                    gPakManagerCanceled = 1;
                    page = PAGE_CLOSE;
                } else if (gPakManagerForced) {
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
                gPakAccessInterrupted = 0;
                __builtin_memcpy(gPakConfirmationCaption, gDeleteNotePrompt, 23);
                SELECT_SOUND();
                choice = show_pak_dialog(10, 1);
                action = request_pak_access(7);
                if (!action && !gPakAccessInterrupted) {
                    if (choice == gPakYes) {
                        controller_lock_serial();
                        status = pfs_delete_file(gMenuPak,
                                                 gPakDirectoryFiles[option->value].company,
                                                 gPakDirectoryFiles[option->value].game,
                                                 gPakDirectoryFiles[option->value].name,
                                                 gPakDirectoryFiles[option->value].extension);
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
                        gPakManagerCanceled = 1;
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
            gNewGameRequested = 1;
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
            gPreviousEffectsVolume = gEffectsVolume;
            gPreviousMusicVolume = gMusicVolume;
            page = PAGE_AUDIO;
            break;
        case 59:
            page = PAGE_CONTROLS + gControlStyle;
            SELECT_SOUND();
            gPreviousControlStyle = gControlStyle;
            break;
        case 60:
            gCreditsRequested = 1;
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
            gPreviousEffectsVolume = gEffectsVolume;
            gPreviousMusicVolume = gMusicVolume;
            page = PAGE_AUDIO;
            break;
        case 59:
            page = PAGE_CONTROLS + gControlStyle;
            SELECT_SOUND();
            gPreviousControlStyle = gControlStyle;
            break;
        case 60:
            gCreditsRequested = 1;
            page = PAGE_CLOSE;
            SELECT_SOUND();
            break;
        case 61:
            SELECT_SOUND();
            __builtin_memcpy(gPakConfirmationCaption, gQuitGamePrompt, 31);
            if (show_pak_dialog(10, 0) == gPakYes) {
                SELECT_SOUND();
                gLoadSaveRequested = 0;
                gExitRoom = 1;
                gExitEpisode = 1;
                gReturnToTitle = 1;
                page = PAGE_CLOSE;
            } else {
                BACK_SOUND();
            }
            break;
        }
        break;
    case PAGE_SAVE:
        /* Even choices load a file. Each adjacent odd choice writes that slot. */
        gPakAccessInterrupted = 0;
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
                if (gGameNoteHeader.occupied & 1) {
                    slot = 1;
                }
                break;
            case 86: case 87:
                if (gGameNoteHeader.occupied & 2) {
                    slot = 2;
                }
                break;
            case 88: case 89:
                if (gGameNoteHeader.occupied & 4) {
                    slot = 3;
                }
                break;
            }
            status = pak_read_slot(&gGameNoteHeader, slot - 1, preview);
            chapter = -1;
            if (!status) {
                chapter = preview[0];
                minutes = preview[1] / 60;
                hours = minutes / 60;
                wholeHourMinutes = hours * 60;
                minutes -= wholeHourMinutes;
                format_to_string(gSavePreviewTimeText, gSavePreviewTimeFormat, hours, minutes);
            } else {
                gSavePreviewTimeText[0] = 0;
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
            if (!gPakAccessInterrupted && !pak_read_slot(&gGameNoteHeader, slot, gSaveBuffer)) {
                SELECT_SOUND();
                __builtin_memcpy(gPakConfirmationCaption, gLoadGamePrompt, 31);
                if (!gPakAccessInterrupted && show_pak_dialog(10, 1) == gPakYes) {
                    if (!gPakAccessInterrupted && !(status = pak_read_slot(&gGameNoteHeader, slot, gSaveBuffer))) {
                        page = PAGE_CLOSE;
                        read_save_episode();
                        gLoadSaveRequested = 1;
                        gExitRoom = 1;
                        gExitEpisode = 1;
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
            status = pak_read_slot(&gGameNoteHeader, slot, gSaveBuffer);
            if (!status) {
                SELECT_SOUND();
            }
            __builtin_memcpy(gPakConfirmationCaption, gOverwriteGamePrompt, 46);
            if (!gPakAccessInterrupted && (status || show_pak_dialog(10, 1) == gPakYes)) {
                save = pack_episode_save();
                if (!gPakAccessInterrupted && !(status = pak_write_slot(&gGameNoteHeader, slot, save))) {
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
        gPakAccessInterrupted = 0;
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
                if (gGameNoteHeader.occupied & 1) {
                    slot = 1;
                }
                break;
            case 86:
                if (gGameNoteHeader.occupied & 2) {
                    slot = 2;
                }
                break;
            case 88:
                if (gGameNoteHeader.occupied & 4) {
                    slot = 3;
                }
                break;
            }
            status = pak_read_slot(&gGameNoteHeader, slot - 1, preview);
            chapter = -1;
            if (!status) {
                chapter = preview[0];
                minutes = preview[1] / 60;
                hours = minutes / 60;
                wholeHourMinutes = hours * 60;
                minutes -= wholeHourMinutes;
                format_to_string(gSavePreviewTimeText, gSavePreviewTimeFormat, hours, minutes);
            } else {
                gSavePreviewTimeText[0] = 0;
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
            if (!gPakAccessInterrupted && !(status = pak_read_slot(&gGameNoteHeader, slot, gSaveBuffer))) {
                page = PAGE_CLOSE;
                read_save_episode();
                gLoadSaveRequested = 1;
                gExitRoom = 1;
                gExitEpisode = 1;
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
            if (gMenuMode != 1) {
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
            gMusicVolume = pak_option_value(76);
            music_set_master_volume(2, gMusicVolume * 327);
            if (gMenuPreviewSong && !music_count_handle(gMenuPreviewMusicHandle)) {
                gMenuPreviewMusicHandle = music_start_song(gMenuPreviewSong);
            }
            break;
        case (s32)0x8000004D:
            gEffectsVolume = pak_option_value(77);
            music_set_master_volume(1, gEffectsVolume * 327);
            if (!music_count_handle(gMenuPreviewEffectHandle)) {
                gMenuPreviewEffectHandle = play_sound_effect(NULL, 0x72, 0, 4096);
            }
            break;
        }
        break;
    case PAGE_CONTROLS:
    case PAGE_CONTROLS + 1:
        switch (action) {
        default:
        case MENU_START:
            if (gMenuMode != 1) {
                page = PAGE_CLOSE;
                gControlStyle = gPreviousControlStyle;
                BACK_SOUND();
            }
            break;
        case MENU_BACK:
            gControlStyle = gPreviousControlStyle;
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
                if (++gControlStyle >= 2) {
                    gControlStyle = 0;
                }
                clear_pak_selection();
                page = PAGE_CONTROLS + gControlStyle;
                break;
            case 109:
                if (--gControlStyle < 0) {
                    gControlStyle = 1;
                }
                clear_pak_selection();
                page = PAGE_CONTROLS + gControlStyle;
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
