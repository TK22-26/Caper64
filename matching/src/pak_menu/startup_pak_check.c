#include "room_pak.h"

s32 bind_font_textures(void);
void load_pak_font(void);

void startup_pak_check(void)
{
    bind_font_textures();
    load_pak_font();
    D_80095284 = 0;
    if (!controller_detect_accessory(0, 1)) {
        show_pak_dialog(9, 0);
    } else {
        if (open_pak_manager(0) != 1) {
            request_pak_access(4);
        }
        D_80095284 = 1;
    }
}
