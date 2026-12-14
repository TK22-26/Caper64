#include "room_script.h"
#include "room_motion.h"

void plan_actor_turn(RoomActor *actor, RoomScriptState *state)
{
    RoomPoint target;
    u32 bearing;
    s32 turn, current;

    target = state->target;
    find_actor_escape(state->floor, &actor->position, &target, &target);
    bearing = -heading_integer(0, 0, -target.z, target.x) & 0xFFF;
    turn = -heading_integer(-actor->position.z, actor->position.x, -target.z, target.x) & 0xFFF;
    bearing = (turn - bearing) & 0xFFF;
    current = actor->angles.y & 0xFFF;
    turn = (turn - current) & 0xFFF;
    state->heading = current * 4096;
    state->turnFrames = state->speed;
    state->turnTimer = state->turnStep;

    if (turn >= 2048) {
        turn -= 4096;
    }
    if ((turn < 0 ? -turn : turn) > 256) {
        if (bearing < 2048) {
            if (turn < 0) {
                turn &= 0xFFF;
            }
        } else if (turn > 0) {
            turn -= 4096;
        }
    }
    if ((turn < 0 ? -turn : turn) > 2048) {
        state->turnFrames *= 2;
        state->turnTimer *= 2;
    }
    state->turnVelocity = (turn * 4096) / state->turnFrames;
}
