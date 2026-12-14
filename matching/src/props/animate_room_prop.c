#include "room_actors.h"

void animate_room_prop(RoomProp *prop)
{
    RoomPropState *state = &prop->state;
    if (prop->actor.suspended) {
        return;
    }
    if (state->clip) {
        animation_apply_frame(&prop->actor, state->joints, state->clip, state->frame, NULL);
        prop->actor.transformValid = 0;
        if (++state->frame >= state->clip->frameCount) {
            state->frame = 0;
        }
    }
}
