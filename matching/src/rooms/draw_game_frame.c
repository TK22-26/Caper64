#include "room_lighting.h"
#include "room_runtime.h"
#include "scene_view.h"

s32 draw_game_frame(s32 frame) {
    Basis **view = gActiveCamera;
    s32 drawn = 0;

    if (*view != NULL) {
        bind_viewport(gRoomViewport, frame, 0);
        emit_scene_lighting(&gSceneLighting.ambient, gSceneLighting.lights, gSceneLightCount);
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
