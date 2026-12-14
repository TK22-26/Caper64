#include "room_actors.h"

void unlock_player(RoomPlayer *player)
{
    player->state.locked = 0;
    player->state.action = 0;
}
