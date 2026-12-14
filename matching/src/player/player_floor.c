#include "room_actors.h"

RoomFloor *player_floor(RoomPlayer *player)
{
    return player->state.floor;
}
