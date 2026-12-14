#include "room_pak.h"

s32 pak_find_file(s32 *used)
{
    s32 capacity, number;
    s32 result = -1;
    s32 error;

    *used = 16;
    do {
        error = pfs_file_count(&D_80095B50, &capacity, used);
        if (!error) {
            if (*used > 0) {
                error = pfs_find_file(&D_80095B50, D_80095BB8, D_80095BBC,
                                      D_80095BC0, D_80095BD0, &number);
                if (!error) {
                    result = number;
                }
            }
        } else if (error == PAK_CHANGED) {
            /* The retail loop always recounts after a change, even if reinitialization fails. */
            error = pfs_initialize(controller_serial_queue(), &D_80095B50, 0);
            error = PAK_CHANGED;
        }
    } while (error == PAK_CHANGED);
    return result;
}
