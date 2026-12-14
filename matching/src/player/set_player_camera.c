#include "room_actors.h"

void set_player_camera(RoomPlayer *player, RoomShot *shot)
{
    void *camera = player->state.camera;

    D_800C02C8[0] = camera;
    oriented_camera_pose_q12(camera, &shot->eye, &shot->target, &shot->up);
    change_clip_planes(shot->fieldOfView, shot->nearClip, shot->farClip, D_800BB7F0);
    apply_camera_lighting(player, shot);
    update_listener_position(&player->actor.position);
    update_listener_orientation(camera);
}
