#include "room_script.h"

void update_script_actor(RoomScriptActor *body)
{
    RoomScriptState *state = &body->state;

    if (body->actor.suspended) {
        return;
    }
    advance_script_actor(&body->actor, state);
    if (state->shadow) {
        update_actor_shadow(&body->actor, state);
    }
    if (body->actor.brightness != 4096) {
        pulse_script_actor(&body->actor, state);
    }
    if (state->voice) {
        update_sound_source((SoundActor *)body, state->voice);
    }
}
