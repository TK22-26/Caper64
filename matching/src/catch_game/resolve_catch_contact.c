#include "room_catch.h"
#include "sound_source.h"

s32 resolve_catch_contact(RoomActor *actor, RoomActor *falling)
{
    CatchState *state = &((Catcher *)actor)->state;
    RoomPoint point, hit, delta;

    if (state->leftCount < CATCH_STACK_LIMIT &&
        contact_test_object_node(falling, state->leftTop, &point, &hit)) {
        state->leftTop = state->joints[CATCH_LEFT_FIRST + state->leftCount];
        node_set_flag(state->leftTop, 1);
        state->leftCount++;
        object_destroy(falling);
        state->leftFrame = 0;
        state->caughtLeft = 1;
        play_sound_effect(actor, 0x36, 0, 4096);
        return 0;
    }
    if (state->rightCount < CATCH_STACK_LIMIT &&
        contact_test_object_node(falling, state->rightTop, &point, &hit)) {
        state->rightTop = state->joints[CATCH_RIGHT_FIRST + state->rightCount];
        node_set_flag(state->rightTop, 1);
        state->rightCount++;
        object_destroy(falling);
        state->rightFrame = 0;
        state->caughtRight = 1;
        play_sound_effect(actor, 0x36, 0, 4096);
        return 0;
    }
    if (contact_test_object_node(falling, state->joints[CATCH_HEAD], &point, &hit)) {
        delta.x = delta.y = delta.z = 0;
        if (contact_resolve_motion(&point, &falling->velocity, &hit, &delta, 0xFFFF)) {
            falling->velocity.x -= falling->velocity.x >> 3;
            falling->velocity.y -= falling->velocity.y >> 3;
            falling->velocity.z -= falling->velocity.z >> 3;
            state->headFrame = 0;
            state->headHit = 1;
            play_sound_effect(actor, 0x39, 0, 4096);
            return 1;
        }
    } else if (contact_test_objects(falling, actor, &point, &hit)) {
        delta.x = delta.y = delta.z = 0;
        if (contact_resolve_motion(&point, &falling->velocity, &hit, &delta, 0xFFFF)) {
            falling->velocity.x -= falling->velocity.x >> 3;
            falling->velocity.y -= falling->velocity.y >> 3;
            falling->velocity.z -= falling->velocity.z >> 3;
            return 1;
        }
    }
    return 0;
}
