#include "room_runtime.h"
#include "scene_view.h"

extern u8 gSceneLighting[];
extern s32 gSceneLightCount;

s32 draw_game_frame(s32 frame) {
    Basis **view = gActiveCamera;
    s32 drawn = 0;

    if (*view != NULL) {
        bind_viewport(gRoomViewport, frame, 0);
        emit_scene_lighting(gSceneLighting, gSceneLighting + 8, gSceneLightCount);
        set_scene_view(*view);
        if (gHorizonSprite != NULL) {
            draw_horizon(gHorizonSprite, gRoomViewport);
        }
        object_reset_depth_buckets();
        object_collect_near_camera();
        drawn = draw_sorted_objects();
        draw_game_hud(frame);
    }
    return drawn;
}
