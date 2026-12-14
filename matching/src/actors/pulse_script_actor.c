#include "room_script.h"

void pulse_script_actor(RoomActor *actor, RoomScriptState *state)
{
    if (state->brightness < 0xC00) {
        state->pulseStep = 0x80;
        state->brightness = 0xBFF;
    }
    if (state->brightness >= 0xFFF) {
        state->brightness = 0xFFF;
        state->pulseStep = -0x80;
    }
    state->brightness += state->pulseStep;
    actor->brightness = state->brightness;
}
