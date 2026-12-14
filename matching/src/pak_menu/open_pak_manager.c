#include "room_pak.h"

s32 open_pak_manager(s32 force)
{
    s32 menu, previous;

    D_800BAFC0 = D_800BFB50;
    controller_copy_input(&D_800BFB50);
    D_8009527C = 0;
    initialize_pak_status();

    if (force || (D_800BFB50.buttons & 0x1000)) {
        menu = D_80086EBC;
        previous = D_80086EC0;
        D_80086EA8 = force;
        D_80086ECC = 2;
        run_menu_pages(2);
        if (menu) {
            D_80086EBC = menu;
            D_80086EC0 = previous;
            initialize_menu_page();
        }
    }
    return D_8009527C;
}
