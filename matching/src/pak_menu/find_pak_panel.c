#include "room_pak.h"

PakPanel *find_pak_panel(s32 id)
{
    PakPanel *result = NULL;
    u32 i;

    if (id > 0 && gMenuPanelCount) {
        for (i = 0; i < gMenuPanelCount; i++) {
            if (gMenuPanels[i].id == id) {
                result = &gMenuPanels[i];
                break;
            }
        }
    }
    return result;
}
