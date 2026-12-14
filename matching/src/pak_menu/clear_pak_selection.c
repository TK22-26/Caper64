#include "room_pak.h"

s32 clear_pak_selection(void)
{
    u32 i;
    s32 id = 0;

    for (i = 0; i < D_80086EB8; i++) {
        if (D_80086EB4[i].selected) {
            id = D_80086EB4[i].id;
            D_80086EB4[i].selected = 0;
        }
    }
    return id;
}
