#include "room_pak.h"

s32 clear_pak_selection(void)
{
    u32 i;
    s32 id = 0;

    for (i = 0; i < gMenuOptionCount; i++) {
        if (gMenuOptions[i].selected) {
            id = gMenuOptions[i].id;
            gMenuOptions[i].selected = 0;
        }
    }
    return id;
}
