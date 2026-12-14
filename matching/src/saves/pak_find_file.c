#include "room_pak.h"

s32 pak_find_file(s32 *used)
{
    s32 capacity, number;
    s32 result = -1;
    s32 error;

    *used = 16;
    do {
        error = pfs_file_count(&gSavePak, &capacity, used);
        if (!error) {
            if (*used > 0) {
                error = pfs_find_file(&gSavePak, gPakNoteCompanyCode, gPakNoteGameCode,
                                      gPakNoteName, gPakNoteExtension, &number);
                if (!error) {
                    result = number;
                }
            }
        } else if (error == PAK_CHANGED) {
            /* The retail loop always recounts after a change, even if reinitialization fails. */
            error = pfs_initialize(controller_serial_queue(), &gSavePak, 0);
            error = PAK_CHANGED;
        }
    } while (error == PAK_CHANGED);
    return result;
}
