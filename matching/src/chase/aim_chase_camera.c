#include "riders.h"

void aim_chase_camera(Rider *rider, RideState *ride) {
    Float3 position;
    f32 distance;

    (void)rider;
    (void)ride;
    spline_position_and_angles(&gChaseCameraPath, &position, NULL);
    gChaseCamera.eye.x = position.x;
    gChaseCamera.eye.y = position.y;
    gChaseCamera.eye.z = position.z;
    distance = distance_int3(&gRider->actor.position, &gChaseCamera.eye);
    gChaseCamera.eye.y += 500;
    gChaseCamera.target = gRider->actor.position;
    oriented_camera_pose_q12(&gChaseView, &gChaseCamera.eye, &gChaseCamera.target, &gChaseCamera.up);
    change_clip_planes(gChaseCamera.fieldOfView, gChaseCamera.nearClip, gChaseCamera.farClip, gRoomViewport);
    if (distance > 1800.0) {
        distance = 0.0f;
    } else {
        distance = (1800.0 - distance) / (1800.0 / 110.0);
    }
    set_spline_speed(&gChaseCameraPath, distance);
}
