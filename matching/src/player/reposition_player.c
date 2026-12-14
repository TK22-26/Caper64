#include "room_motion.h"

void reposition_player(RoomActor *actor, RoomPoint *position)
{
    RoomPlayerState *state = &((RoomPlayer *)actor)->state;
    RoomPoint move, velocity;
    RoomFloor *next;

    next = find_floor_triangle(D_800B2F70, position);
    if (next) {
        actor->position = *position;
        state->floor = next;
    } else {
        move.x = velocity.x = (position->x - actor->position.x) * 4096;
        move.z = velocity.z = (position->z - actor->position.z) * 4096;
        move_on_triangle_mesh(D_800B2F70, state->floor, &next, &actor->position,
                              &move, &velocity, 70, 0);
        state->floor = next;
        actor->position.x += move.x / 4096;
        actor->position.z += move.z / 4096;
    }
    actor->transformValid = 0;
}
