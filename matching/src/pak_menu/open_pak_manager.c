#include "room_pak.h"

s32 open_pak_manager(s32 force)
{
    s32 menu, previous;

    gPrevPad = gPad;
    controller_copy_input(&gPad);
    gPakManagerCanceled = 0;
    initialize_pak_status();

    if (force || (gPad.buttons & 0x1000)) {
        menu = gMenuPage;
        previous = gMenuMode;
        gPakManagerForced = force;
        gMenuBlackFrames = 2;
        run_menu_pages(2);
        if (menu) {
            gMenuPage = menu;
            gMenuMode = previous;
            initialize_menu_page();
        }
    }
    return gPakManagerCanceled;
}
