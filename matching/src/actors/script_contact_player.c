#include "room_contact.h"

s32 script_contact_player(RoomActor *actor, RoomActor *player)
{
    RoomScriptState *state = &((RoomScriptActor *)actor)->state;
    RoomPoint first, second, motionA, motionB;

    motionB.x = motionB.y = motionB.z = 0;
    if (state->collision == 3) {
        if (contact_test_objects(player, actor, &first, &second)) {
            if (state->script &&
                update_script(state->script, actor, state, 1, 0, state->floorId, player)) {
                if (contact_resolve_ground_motion(&first, &player->velocity, &second, &motionB, 0xA000)) {
                    return 1;
                }
            }
        }
    } else if (contact_test_objects_moving(player, actor, &first, &second, &motionA, &motionB)) {
        if (state->script &&
            update_script(state->script, actor, state, 1, 0, state->floorId, player)) {
            /* The player keeps the same motion and weight with or without a floor.
             * GCC merges these paths after register allocation. No floor read
             * remains, but a direct call changes the register used for the script. */
            RETURN_ON_MOVING_CONTACT(state->floor, &first, &second, &motionB,
                                     &player->velocity, 0xA000, &player->velocity, 0xA000);
        }
    }
    return 0;
}
