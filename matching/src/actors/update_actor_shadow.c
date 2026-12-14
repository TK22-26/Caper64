#include "room_script.h"

void update_actor_shadow(RoomActor *actor, RoomScriptState *state)
{
    s32 height, scale;

    if (state->shadow->parent) {
        if (!actor->transformsReady) {
            object_build_transforms(actor);
        }
        height = state->shadow->parent->transform.row[3][1] / 4096;
    } else {
        height = actor->position.y;
    }

    state->shadow->translation.y = state->groundY - height;
    scale = -state->shadow->translation.y * 2;
    if (scale > 0xE00) {
        scale = 0xE00;
    }
    scale = 4096 - scale;
    state->shadow->scale.x = (state->shadowX * scale) / 4096;
    state->shadow->scale.z = (state->shadowZ * scale) / 4096;
    state->shadow->translation.y += 6;
    actor->transformsReady = 0;
}
