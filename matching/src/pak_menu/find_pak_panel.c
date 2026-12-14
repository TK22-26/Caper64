#include "room_pak.h"

PakPanel *find_pak_panel(s32 id)
{
    PakPanel *result = NULL;
    u32 i;

    if (id > 0 && D_80086EB0) {
        for (i = 0; i < D_80086EB0; i++) {
            if (D_80086EAC[i].id == id) {
                result = &D_80086EAC[i];
                break;
            }
        }
    }
    return result;
}
