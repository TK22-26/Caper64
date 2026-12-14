#include "room_script.h"
#include "room_motion.h"

void position_script_actor(RoomActor *actor, RoomPoint *position)
{
    RoomScriptState *state = &((RoomScriptActor *)actor)->state;
    RoomPoint move, velocity;
    RoomFloor *next;

    if (state->floor) {
        next = find_floor_triangle(D_800B2F70, position);
        if (next) {
            actor->position = *position;
            state->floor = next;
        } else {
            move.x = velocity.x = (position->x - actor->position.x) * 4096;
            move.z = velocity.z = (position->z - actor->position.z) * 4096;
            move_on_triangle_mesh(D_800B2F70, state->floor, &next, &actor->position,
                                  &move, &velocity, state->targetStep, 0);
            state->floor = next;
            actor->position.x += move.x / 4096;
            actor->position.z += move.z / 4096;
        }
    } else {
        actor->position = *position;
    }
    actor->transformValid = 0;
}
