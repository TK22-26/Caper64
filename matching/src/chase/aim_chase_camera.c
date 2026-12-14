#include "riders.h"

void aim_chase_camera(Rider *rider, RideState *ride) {
    Float3 position;
    f32 distance;

    (void)rider;
    (void)ride;
    spline_position_and_angles(&D_80095568, &position, NULL);
    D_800955F8.eye.x = position.x;
    D_800955F8.eye.y = position.y;
    D_800955F8.eye.z = position.z;
    distance = distance_int3(&D_80095664->actor.position, &D_800955F8.eye);
    D_800955F8.eye.y += 500;
    D_800955F8.target = D_80095664->actor.position;
    oriented_camera_pose_q12(&D_80095670, &D_800955F8.eye, &D_800955F8.target, &D_800955F8.up);
    change_clip_planes(D_800955F8.fieldOfView, D_800955F8.nearClip, D_800955F8.farClip, D_800BB7F0);
    if (distance > 1800.0) {
        distance = 0.0f;
    } else {
        distance = (1800.0 - distance) / (1800.0 / 110.0);
    }
    set_spline_speed(&D_80095568, distance);
}
