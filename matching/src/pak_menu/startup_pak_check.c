#include "room_pak.h"
#include "screen_text.h"

void startup_pak_check(void)
{
    bind_font_textures();
    load_pak_font();
    gStartupPakCheckComplete = 0;
    if (!controller_detect_accessory(0, 1)) {
        show_pak_dialog(9, 0);
    } else {
        if (open_pak_manager(0) != 1) {
            request_pak_access(4);
        }
        gStartupPakCheckComplete = 1;
    }
}
