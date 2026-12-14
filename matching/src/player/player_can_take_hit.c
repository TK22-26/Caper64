#include "room_actors.h"

s32 player_can_take_hit(RoomPlayer *player)
{
    return player->state.cooldown == 0;
}
