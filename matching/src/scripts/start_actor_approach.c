#include "room_approach.h"
#include "room_motion.h"

void start_actor_approach(ApproachCommand *command, RoomActor *actor,
                          RoomScriptState *state, RoomActor *target) {
    void *clip;
    RoomFloor *floor;

    if (actor != NULL && state != NULL && target != NULL) {
        floor = find_floor_triangle(gRoomMesh, &actor->position);
        state->floor = floor;
        if (floor != NULL) {
            state->floorId = floor->id;
            state->path.spline = NULL;
            clip = resource_load_commands(gResourceCatalog, command->animation);
            if (state->clip != clip) {
                state->frame = 0;
            }
            state->clip = clip;
            state->step = 1;
            state->loop = 1;
            state->targetStep = command->targetStep;
            state->turnStep = command->turnStep;
            state->speed = command->speed;
            state->range = command->packedRange;
            state->approach = state->range >> 20;
            state->range = state->rangeLimit = state->range & 0xFFFFF;
            actor->angles.y &= 0xFFF;
            state->target = target->position;
            plan_actor_turn(actor, state);
            state->mode = 4;
        }
    }
}
