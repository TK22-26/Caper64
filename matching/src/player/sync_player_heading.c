#include "room_actors.h"

void sync_player_heading(RoomPlayer *player)
{
    RoomShot *shot = player->state.floor->shot;
    if (shot) {
        player->state.steeringYaw = player->state.cameraYaw =
            -heading_integer(-shot->eye.z, shot->eye.x, -shot->target.z, shot->target.x);
    }
}
