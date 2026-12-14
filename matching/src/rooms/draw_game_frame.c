#include "room_runtime.h"
#include "screen_graphics.h"

extern u8 D_800849D0[];
extern s32 D_800BB9D8;
extern void set_scene_view(void *camera);
extern void object_reset_depth_buckets(void);
extern void object_collect_near_camera(void);
extern s32 draw_sorted_objects(void);
extern void draw_game_hud(s32 frame);

s32 draw_game_frame(s32 frame) {
    void **view = D_800C02C8;
    s32 drawn = 0;

    if (*view != NULL) {
        bind_viewport(D_800BB7F0, frame, 0);
        emit_scene_lighting(D_800849D0, D_800849D0 + 8, D_800BB9D8);
        set_scene_view(*view);
        if (D_800B2E40 != NULL) {
            draw_horizon(D_800B2E40, D_800BB7F0);
        }
        object_reset_depth_buckets();
        object_collect_near_camera();
        drawn = draw_sorted_objects();
        draw_game_hud(frame);
    }
    return drawn;
}
