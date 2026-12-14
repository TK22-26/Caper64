#include "room_inventory.h"
#include "game_dialogue.h"
#include "scheduler.h"
#include "display_list.h"

enum { RETRACE = 1, FRAME_DONE = 2, PRE_NMI = 3 };

extern u8 D_80084A48[];

s32 build_inventory_carousel(RoomPad *current, RoomPad *previous);
void update_inventory_carousel(RoomPad *current, RoomPad *previous);
s32 draw_game_frame(s32 frame);
void emit_colored_rectangle(s32 x, s32 y, s32 width, s32 height, u8 r, u8 g, u8 b, u8 a);
void set_scene_view(void *camera);
void object_reset_depth_buckets(void);
void object_sort_list_a(void);
s32 draw_sorted_objects(void);

#define SET_FOG_FACTOR(scale, offset) EMIT(0xDB080000, ((scale) << 16) | ((offset) & 0xFFFF))
#define SET_ENVIRONMENT_COLOR(r, g, b, a) \
    EMIT(0xFB000000, ((u32)(r) << 24) | ((g) << 16) | ((b) << 8) | (a))

void inventory_screen(void)
{
    void *message;
    s32 ticks = 0;
    u32 pending = 0;

    if (build_inventory_carousel(&D_800BFB50, &D_800BAFC0)) {
        play_sound_effect(NULL, 205, 0, 4096);
    } else {
        play_sound_effect(NULL, 210, 0, 4096);
    }
    while (receive_message(&D_800C07C8, &message, NO_BLOCK) == -1) {}
    D_800BAFC0 = D_800BFB50;
    controller_copy_input(&D_800BFB50);
    while (!D_80094DC0 || pending) {
        receive_message(&D_800C07C8, &message, BLOCK);
        switch (*(s16 *)message) {
        case RETRACE:
            if (!D_80094DC0 && (ticks & 1)) {
                D_800BAFC0 = D_800BFB50;
                controller_copy_input(&D_800BFB50);
                update_inventory_carousel(&D_800BFB50, &D_800BAFC0);
                if (pending < 2) {
                    begin_scene_list(D_80094D00, 1);
                    draw_game_frame(1);
                    SET_FOG_FACTOR(25600, -25344);
                    bind_viewport(D_80094D00, 1, 1);
                    emit_scene_lighting(D_80084A48, D_80084A48 + 8, 2);
                    SET_ENVIRONMENT_COLOR(224, 224, 224, 255);
                    emit_colored_rectangle(0, 0, 480, 240, 0, 0, 96, 128);
                    set_scene_view(&D_80094D80);
                    object_reset_depth_buckets();
                    object_sort_list_a();
                    draw_sorted_objects();
                    draw_inventory_caption();
                    pending++;
                    submit_scene_list(&D_800C07C8);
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
