#include "room_pak.h"

PakOption *find_pak_option(s32 id, PakOption *options, u32 count, s32 visibility)
{
    PakOption *result = NULL;
    u32 i;

    if (id > 0 && count) {
        for (i = 0; i < count; i++) {
            if (visibility == PAK_VISIBLE) {
                if (options[i].id == id && options[i].visible) {
                    result = &options[i];
                    break;
                }
            } else if (visibility == PAK_HIDDEN) {
                if (options[i].id == id && !options[i].visible) {
                    result = &options[i];
                    break;
                }
            } else if (options[i].id == id) {
                result = &options[i];
                break;
            }
        }
    }
    return result;
}
