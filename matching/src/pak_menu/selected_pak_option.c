#include "room_pak.h"

s32 selected_pak_option(void)
{
    u32 i;
    s32 id = 0;

    for (i = 0; i < gMenuOptionCount; i++) {
        if (gMenuOptions[i].selected) {
            id = gMenuOptions[i].id;
            break;
        }
    }
    return id;
}
