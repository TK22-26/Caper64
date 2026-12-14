#include "room_pak.h"
#include "game_strings.h"

extern const char gPakExtensionSeparator[], gPakNamePadding[], gPakDirectoryRowFormat[], gPakFreePagesFormat[];
extern char gPakFreePagesText[];

s32 refresh_pak_directory(void)
{
    s32 results[16];
    u8 name[17], extension[2];
    s32 i, row, selected;
    s32 status;
    PakOption *option;

    if (!controller_detect_accessory(0, 1)) {
        goto disconnected;
    }
    clear_pak_selection();
    controller_lock_serial();
    status = pfs_initialize(controller_serial_queue(), gMenuPak, 0);
    controller_unlock_serial();
    if (status) {
        return PAK_CANCEL;
    }

    controller_lock_serial();
    row = 0;
    for (i = 0; i < 16; i++) {
        results[i] = pfs_file_info(gMenuPak, i, &gPakDirectoryFiles[i]);
        if (!results[i]) {
            decode_pak_name(gPakDirectoryFiles[i].name, name, 16, 1);
            name[16] = 0;
            decode_pak_name(gPakDirectoryFiles[i].extension, extension, 1, 1);
            extension[1] = 0;
            copy_string(gPakDirectoryNames[row], (char *)name);
            if (extension[0]) {
                append_string(gPakDirectoryNames[row], gPakExtensionSeparator);
                append_string(gPakDirectoryNames[row], (char *)extension);
            } else {
                append_string(gPakDirectoryNames[row], gPakNamePadding);
            }
            row++;
        }
    }
    pfs_free_bytes(gMenuPak, &gPakFreePages);
    gPakFreePages >>= 8;
    controller_unlock_serial();

    if (controller_detect_accessory(0, 1)) {
        selected = 0;
        row = 0;
        for (i = 0; i < 16; i++) {
            option = find_pak_option(i + 4, gPakDirectoryOptions, gPakDirectoryOptionCount, PAK_ANY);
            if (option) {
                option->visible = 0;
            }
            if (!results[i]) {
                option = find_pak_option(row + 4, gPakDirectoryOptions, gPakDirectoryOptionCount, PAK_ANY);
                if (option) {
                    option->visible = 1;
                    option->enabled = 1;
                    if (!selected) {
                        selected = 1;
                        option->selected = 1;
                    }
                    option->value = i;
                    format_to_string(gPakDirectoryRows[row], gPakDirectoryRowFormat, row + 1,
                                     gPakDirectoryNames[row], (u32)gPakDirectoryFiles[i].size >> 8);
                }
                row++;
            }
        }
        format_to_string(gPakFreePagesText, gPakFreePagesFormat, gPakFreePages);
    } else {
disconnected:
        status = gCachedPakStatus;
    }
    return status;
}
