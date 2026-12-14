#include "room_inventory.h"
#include "game_dialogue.h"
#include "scheduler.h"
#include "display_list.h"
#include "scene_view.h"

enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };

extern u8 gItemLighting[];

#define SET_FOG_FACTOR(scale, offset) EMIT(0xDB080000, ((scale) << 16) | ((offset) & 0xFFFF))
#define SET_ENVIRONMENT_COLOR(r, g, b, a) \
    EMIT(0xFB000000, ((u32)(r) << 24) | ((g) << 16) | ((b) << 8) | (a))

void inventory_screen(void)
{
    void *message;
    s32 ticks = 0;
    u32 pending = 0;

    if (build_inventory_carousel(&gPad, &gPrevPad)) {
        play_sound_effect(NULL, 205, 0, 4096);
    } else {
        play_sound_effect(NULL, 210, 0, 4096);
    }
    while (receive_message(&gFrameQueue, &message, NO_BLOCK) == -1) {}
    gPrevPad = gPad;
    controller_copy_input(&gPad);
    while (!gInventoryCloseRequested || pending) {
        receive_message(&gFrameQueue, &message, BLOCK);
        switch (*(s16 *)message) {
        case RETRACE:
            if (!gInventoryCloseRequested && (ticks & 1)) {
                gPrevPad = gPad;
                controller_copy_input(&gPad);
                update_inventory_carousel(&gPad, &gPrevPad);
                if (pending < 2) {
                    begin_scene_list(gInventoryViewport, 1);
                    draw_game_frame(1);
                    SET_FOG_FACTOR(25600, -25344);
                    bind_viewport(gInventoryViewport, 1, 1);
                    emit_scene_lighting(gItemLighting, gItemLighting + 8, 2);
                    SET_ENVIRONMENT_COLOR(224, 224, 224, 255);
                    emit_colored_rectangle(0, 0, 480, 240, 0, 0, 96, 128);
                    set_scene_view(&gInventoryViewMatrix);
                    object_reset_depth_buckets();
                    object_sort_list_a();
                    draw_sorted_objects();
                    draw_inventory_caption();
                    pending++;
                    submit_scene_list(&gFrameQueue);
                }
            }
            ticks++;
            break;
        case FRAME_DONE:
            pending--;
            break;
        case PRE_NMI:
            pending += 3;
            break;
        }
    }
    release_inventory_models();
}
