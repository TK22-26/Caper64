#include "scheduler.h"
#include "resources.h"
#include "screen_graphics.h"
#include "screen_text.h"
#include "startup.h"

extern ScreenFont gSystemFont;
extern ScreenViewport gRoomViewport[];
extern char gSystemFontKey[], gTvStandardMessage[];

void check_tv_standard(void) {
    switch ((s32)gVideoStandard) {
        case VIDEO_NTSC:
            break;
        case VIDEO_PAL:
            /* Render the TV-standard warning to both framebuffers, then stop. */
            begin_scene_list(gRoomViewport, 1);
            gSystemFont.texture = resource_load_secondary(gResourceCatalog, gSystemFontKey);
            draw_font_line(&gSystemFont, 50, 120, gTvStandardMessage, 196, 196, 196, 255);
            submit_scene_list(&gFrameQueue);

            begin_scene_list(gRoomViewport, 1);
            gSystemFont.texture = resource_load_secondary(gResourceCatalog, gSystemFontKey);
            draw_font_line(&gSystemFont, 50, 120, gTvStandardMessage, 196, 196, 196, 255);
            submit_scene_list(&gFrameQueue);
            for (;;) {}
        case VIDEO_MPAL:
            break;
    }
}
