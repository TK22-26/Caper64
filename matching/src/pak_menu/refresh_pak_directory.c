#include "room_pak.h"

extern const char D_800936EC[], D_800936F0[], D_800936F8[], D_80093710[];
extern char D_800876E4[];

s32 pfs_file_info(Pak *pak, s32 number, PakFileInfo *info);
u32 decode_pak_name(u8 *src, u8 *dst, u32 capacity, s32 mask);
char *copy_string(char *destination, const char *source);
char *append_string(char *destination, const char *source);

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
    status = pfs_initialize(controller_serial_queue(), D_80094E30, 0);
    controller_unlock_serial();
    if (status) {
        return PAK_CANCEL;
    }

    controller_lock_serial();
    row = 0;
    for (i = 0; i < 16; i++) {
        results[i] = pfs_file_info(D_80094E30, i, &D_80094E98[i]);
        if (!results[i]) {
            decode_pak_name(D_80094E98[i].name, name, 16, 1);
            name[16] = 0;
            decode_pak_name(D_80094E98[i].extension, extension, 1, 1);
            extension[1] = 0;
            copy_string(D_80095098[row], (char *)name);
            if (extension[0]) {
                append_string(D_80095098[row], D_800936EC);
                append_string(D_80095098[row], (char *)extension);
            } else {
                append_string(D_80095098[row], D_800936F0);
            }
            row++;
        }
    }
    pfs_free_bytes(D_80094E30, &D_80095278);
    D_80095278 >>= 8;
    controller_unlock_serial();

    if (controller_detect_accessory(0, 1)) {
        selected = 0;
        row = 0;
        for (i = 0; i < 16; i++) {
            option = find_pak_option(i + 4, D_800879C4, D_80088150, PAK_ANY);
            if (option) {
                option->visible = 0;
            }
            if (!results[i]) {
                option = find_pak_option(row + 4, D_800879C4, D_80088150, PAK_ANY);
                if (option) {
                    option->visible = 1;
                    option->enabled = 1;
                    if (!selected) {
                        selected = 1;
                        option->selected = 1;
                    }
                    option->value = i;
                    format_to_string(D_80095298[row], D_800936F8, row + 1,
                                     D_80095098[row], (u32)D_80094E98[i].size >> 8);
                }
                row++;
            }
        }
        format_to_string(D_800876E4, D_80093710, D_80095278);
    } else {
disconnected:
        status = D_80086ED4;
    }
    return status;
}
