#include "room_actors.h"
#include "sound_source.h"

void player_pose_sound(RoomActor *actor, u16 effect)
{
    RoomPlayerState *state = &((RoomPlayer *)actor)->state;
    RoomShot *shot;

    if (effect & 0x8000) {
        effect = (effect & 0x7FFF) + state->floor->id;
    }
    shot = state->floor->shot;
    if (shot) {
        update_listener_position(&shot->eye);
    }
    play_sound_effect(actor, effect, 0, 4096);
    update_listener_position(&actor->position);
}
