#include "room_contact.h"

s32 script_contact_actor(RoomActor *other, RoomActor *actor)
{
    RoomScriptState *otherState = &((RoomScriptActor *)other)->state;
    RoomScriptState *state = &((RoomScriptActor *)actor)->state;
    RoomPoint first, second, motionA, motionB;

    if (!otherState->collision || !state->collision) {
        return 0;
    }
    if (state->collision == 2) {
        if (contact_test_objects_moving(actor, other, &first, &second, &motionA, &motionB) &&
            update_script(state->script, actor, state, 2, 0, state->floorId, actor)) {
            if (otherState->floor) {
                RETURN_ON_MOVING_CONTACT(state->floor, &first, &second, &other->velocity,
                                         &actor->velocity, 0x8000, &motionA, 0);
            } else if (state->floor) {
                if (contact_resolve_ground_motion(&first, &actor->velocity, &second, &motionB, 0xFFFF)) {
                    return 1;
                }
            }
        }
    } else if (contact_test_objects_moving(actor, other, &first, &second, &motionA, &motionB)) {
        if (otherState->floor) {
            RETURN_ON_MOVING_CONTACT(state->floor, &first, &second, &other->velocity,
                                     &actor->velocity, 0x8000, &motionA, 0);
        } else if (state->floor) {
            if (contact_resolve_ground_motion(&first, &actor->velocity, &second, &motionB, 0xFFFF)) {
                return 1;
            }
        }
    }
    return 0;
}
