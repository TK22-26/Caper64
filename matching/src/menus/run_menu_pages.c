#include "room_pak.h"
#include "screen_graphics.h"

enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };

extern s32 D_800C0DD0;
extern ScreenViewport D_800BFDB0[];

void music_set_volume(s32 handle, s32 volume);
void music_stop_group(s32 group, s32 fade);

s32 run_menu_pages(s32 mode)
{
    s16 *message;
    s32 timeout = 0;
    s32 changing = 0;
    /* The three caller modes are exhaustive. No other value sets the initial page. */
    s32 page, action;

    D_80086EC4 = 0;
    D_80095280 = 0;
    switch (mode) {
    case 0:
        D_80086EBC = page = 5;
        break;
    case 1:
        D_80086EBC = page = 2;
        break;
    case 2:
        D_80086EBC = page = 1;
        break;
    }
    D_80086EC0 = mode;
    if (initialize_menu_page()) {
        while (receive_message(&D_800C07C8, (void **)&message, 0) == -1) {}
        while (D_80086EBC || D_80086EC4 > 0) {
            if (changing && D_80086EC4 <= 0) {
                if (D_80086EBC == 2 || D_80086EBC == 3) {
                    if (D_800C0DD0) {
                        music_set_volume(D_800C0DD0, 128);
                    }
                } else if (page == 2 || page == 3) {
                    if (D_800C0DD0) {
                        music_set_volume(D_800C0DD0, 0);
                    }
                }
                changing = 0;
                release_menu_page();
                page = D_80086EBC;
                if (!initialize_menu_page()) {
                    D_80086EBC = 0;
                }
            }

            receive_message(&D_800C07C8, (void **)&message, 1);
            switch (*message) {
            case RETRACE:
                if (!changing && D_80086EBC && (D_800C02D0 & 1) && !D_80086EC4) {
                    if (controller_detect_accessory(0, 1)) {
                        D_800BAFC0 = D_800BFB50;
                        controller_copy_input(&D_800BFB50);
                        action = read_menu_input(&D_800BFB50, &D_800BAFC0);
                        if (action) {
                            D_80086EBC = handle_menu_action(action);
                            if (D_80086EBC != page) {
                                changing = 1;
                                D_80086EBC &= 0x7FFFFFFF;
                            }
                        }
                    }
                    if (D_80086EC4 <= 0) {
                        begin_scene_list(D_800BFDB0, 1);
                        bind_viewport(D_800BFDB0, 0, 0);
                        draw_menu_page();
                        submit_scene_list(&D_800C07C8);
                        D_80086EC4++;
                    }
                }
                D_800C02D0++;
                D_80095280++;
                if ((D_80086EBC == 2 || D_80086EBC == 3) && D_80095280 > 900) {
                    D_80086EBC = 0;
                    timeout = 1;
                }
                break;
            case FRAME_DONE:
                D_80086EC4--;
                break;
            case PRE_NMI:
                music_stop_group(3, 0);
                D_80086EC4 += 3;
                break;
            }
        }
        release_menu_page();
    }
    D_80086EC4 = 0;
    return timeout;
}
