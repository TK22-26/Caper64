#include "room_actors.h"
#include "scene_view.h"

extern s32 D_800BB0A0;
extern f32 sqrtf(f32 value);
extern s32 player_camera_yaw(RoomPlayer *player);

void draw_horizon(ScreenSprite *horizon, void *viewport) {
    ScreenViewport *view = viewport;
    Vector3 forward, direction;
    s32 distance, pitch, baseline;
    s32 top, bottom, startS, startT;
    s32 dx, dy;
    f32 scale;

    /* Project the camera's forward axis onto the vertical screen axis. */
    forward.x = forward.y = 0;
    forward.z = 0x7FFF;
    transform_q12(&D_800C0960, &forward, &direction);
    distance = sqrtf((f32)direction.x * direction.x + direction.z * direction.z);
    if (distance) {
        pitch = direction.y;
        pitch *= view->focalY;
        pitch /= distance;
    } else {
        pitch = direction.y;
        pitch *= view->focalY;
    }

    /* The projection reads height and top independently of the clipping
     * pass. Retain both reads even when the same viewport is used. */
    do {
        const volatile ScreenViewport *camera = view;
        baseline = camera->height / 2 - pitch + camera->top;
    } while (0);

    dx = (320.0f / view->height) / (4.0f / 3.0f) * 1024.0f;
    dy = (240 << 10) / view->height;
    if (baseline >= 0) {
        bottom = baseline;
        scale = 1.0f / (dy / 1024.0f);
        top = bottom - (s32)((horizon->height - D_800BB0A0) * scale);
        bottom += (s32)(D_800BB0A0 * scale);
        startT = 0;
        if (top < view->top) {
            startT = (view->top - top) * (1.0f / scale) * 1024.0f;
            top = view->top;
        }
        if (bottom > view->height) {
            bottom = view->height;
        }
        if (top < bottom) {
            scale = 1.0f - (dx - 1024) / 1024.0f;
            startS = (view->width / 2) * scale;
            startS += (-player_camera_yaw(D_800BBA80) >> 3) & 511;
            draw_background_strips(horizon, 0, top, view->width, bottom - top, startS, startT, dx, dy);
        }
    }
}
