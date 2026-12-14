#include "room_actors.h"

void steer_player(RoomActor *actor, RoomPlayerState *state)
{
    switch (gControlStyle) {
    case 0:
        steer_camera_relative(actor, state);
        break;
    case 1:
        steer_tank(actor, state);
        break;
    case 2:
        steer_digital(actor, state);
        break;
    }
}
