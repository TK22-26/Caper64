#include "scheduler.h"
#include "screen_graphics.h"
#include "screen_text.h"

extern ScreenFont D_80084F80;
extern ScreenViewport D_800BB7F0[];
extern void *D_800C0D88;
extern char D_80092D04[], D_80092D0C[];
extern void *resource_load_secondary(void *archive, const char *name);

void check_tv_standard(void) {
    switch ((s32)VIDEO_STANDARD) {
        case VIDEO_NTSC:
            break;
        case VIDEO_PAL:
            /* Render the TV-standard warning to both framebuffers, then stop. */
            begin_scene_list(D_800BB7F0, 1);
            D_80084F80.texture = resource_load_secondary(D_800C0D88, D_80092D04);
            draw_font_line(&D_80084F80, 50, 120, D_80092D0C, 196, 196, 196, 255);
            submit_scene_list(&D_800C07C8);

            begin_scene_list(D_800BB7F0, 1);
            D_80084F80.texture = resource_load_secondary(D_800C0D88, D_80092D04);
            draw_font_line(&D_80084F80, 50, 120, D_80092D0C, 196, 196, 196, 255);
            submit_scene_list(&D_800C07C8);
            for (;;) {}
        case VIDEO_MPAL:
            break;
    }
}
