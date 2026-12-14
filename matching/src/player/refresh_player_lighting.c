#include "room_actors.h"

void refresh_player_lighting(RoomPlayer *player)
{
    if (player->state.floor->shot) {
        apply_camera_lighting(player, player->state.floor->shot);
    }
}
