#include "room_script.h"

void play_actor_sound(RoomScriptActor *body, u16 effect)
{
    s32 pitch = 4096;
    if (effect & 0x8000) {
        effect = (effect & 0x7FFF) + body->state.floorId;
        pitch = body->state.pitch;
    }
    play_sound_effect(body, effect, 0, pitch);
}
