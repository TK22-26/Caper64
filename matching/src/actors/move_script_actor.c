#include "room_script.h"
#include "room_motion.h"

void move_script_actor(RoomActor *actor, RoomScriptState *state)
{
    RoomPoint move, velocity;
    RoomFloor *next;

    move = actor->velocity;
    move_on_triangle_mesh(D_800B2F70, state->floor, &next, &actor->position,
                          &move, &velocity, state->targetStep, 0);
    state->groundY = actor->position.y = plane_height(next, &actor->position);
    actor->velocity = move;
    state->floorId = next->id;
    state->floor = next;
    actor->position.x += move.x / 4096;
    actor->position.y += move.y / 4096;
    actor->position.z += move.z / 4096;
    actor->transformValid = 0;
}
