#include "room_pak.h"
#include "screen_graphics.h"
#include "sequence/playback.h"

enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };

extern s32 gTitleMusicHandle;
extern ScreenViewport gOverlayViewport[];

s32 run_menu_pages(s32 mode)
{
    s16 *message;
    s32 timeout = 0;
    s32 changing = 0;
    /* The three caller modes are exhaustive. No other value sets the initial page. */
    s32 page, action;

    gMenuPendingFrames = 0;
    gMenuIdleRetraces = 0;
    switch (mode) {
    case 0:
        gMenuPage = page = 5;
        break;
    case 1:
        gMenuPage = page = 2;
        break;
    case 2:
        gMenuPage = page = 1;
        break;
    }
    gMenuMode = mode;
    if (initialize_menu_page()) {
        while (receive_message(&gFrameQueue, (void **)&message, 0) == -1) {}
        while (gMenuPage || gMenuPendingFrames > 0) {
            if (changing && gMenuPendingFrames <= 0) {
                if (gMenuPage == 2 || gMenuPage == 3) {
                    if (gTitleMusicHandle) {
                        music_set_volume(gTitleMusicHandle, 128);
                    }
                } else if (page == 2 || page == 3) {
                    if (gTitleMusicHandle) {
                        music_set_volume(gTitleMusicHandle, 0);
                    }
                }
                changing = 0;
                release_menu_page();
                page = gMenuPage;
                if (!initialize_menu_page()) {
                    gMenuPage = 0;
                }
            }

            receive_message(&gFrameQueue, (void **)&message, 1);
            switch (*message) {
            case RETRACE:
                if (!changing && gMenuPage && (gRetraceCounter & 1) && !gMenuPendingFrames) {
                    if (controller_detect_accessory(0, 1)) {
                        gPrevPad = gPad;
                        controller_copy_input(&gPad);
                        action = read_menu_input(&gPad, &gPrevPad);
                        if (action) {
                            gMenuPage = handle_menu_action(action);
                            if (gMenuPage != page) {
                                changing = 1;
                                gMenuPage &= 0x7FFFFFFF;
                            }
                        }
                    }
                    if (gMenuPendingFrames <= 0) {
                        begin_scene_list(gOverlayViewport, 1);
                        bind_viewport(gOverlayViewport, 0, 0);
                        draw_menu_page();
                        submit_scene_list(&gFrameQueue);
                        gMenuPendingFrames++;
                    }
                }
                gRetraceCounter++;
                gMenuIdleRetraces++;
                if ((gMenuPage == 2 || gMenuPage == 3) && gMenuIdleRetraces > 900) {
                    gMenuPage = 0;
                    timeout = 1;
                }
                break;
            case FRAME_DONE:
                gMenuPendingFrames--;
                break;
            case PRE_NMI:
                music_stop_group(3, 0);
                gMenuPendingFrames += 3;
                break;
            }
        }
        release_menu_page();
    }
    gMenuPendingFrames = 0;
    return timeout;
}
