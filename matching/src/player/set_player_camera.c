#include "room_actors.h"
#include "sound_source.h"

void set_player_camera(RoomPlayer *player, RoomShot *shot)
{
    Basis *camera = &player->state.camera;

    gActiveCamera[0] = camera;
    oriented_camera_pose_q12(camera, &shot->eye, &shot->target, &shot->up);
    change_clip_planes(shot->fieldOfView, shot->nearClip, shot->farClip, gRoomViewport);
    apply_camera_lighting(player, shot);
    update_listener_position(&player->actor.position);
    update_listener_orientation(camera);
}
