#include "room_actors.h"

s32 dispatch_player_contact(RoomActor *player, RoomActor *other)
{
    if (other->contact) {
        return other->contact(other, player);
    }
    return default_player_contact(player, other);
}
