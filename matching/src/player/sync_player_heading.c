#include "room_actors.h"

s16 heading_integer(s32 x1, s32 z1, s32 x2, s32 z2);

void sync_player_heading(RoomPlayer *player)
{
    RoomShot *shot = player->state.floor->shot;
    if (shot) {
        player->state.steeringYaw = player->state.cameraYaw =
            -heading_integer(-shot->eye.z, shot->eye.x, -shot->target.z, shot->target.x);
    }
}
