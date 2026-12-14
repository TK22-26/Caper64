#include "room_actors.h"
#include "props.h"

void animate_room_prop(RoomProp *prop)
{
    RoomPropState *state = &prop->state;
    if (prop->actor.parent) {
        return;
    }
    if (state->clip) {
        animation_apply_frame(&prop->actor, state->joints, state->clip, state->frame, NULL);
        prop->actor.transformsReady = 0;
        if (++state->frame >= state->clip->frameCount) {
            state->frame = 0;
        }
    }
}
