#include "room_steering.h"

void steer_camera_variant(RoomActor *actor, RoomPlayerState *state)
{
    RoomPoint squares, stick, vector;
    Basis matrix;
    u32 magnitude;

    magnitude = (state->steeringYaw - state->cameraYaw) & 0xFFF;

    if (magnitude < 1024) {
        state->steeringYaw = state->cameraYaw;
    }

    vector.x = 0;
    vector.y = state->steeringYaw;
    vector.z = 0;
    euler_rotation_q12(&vector, &matrix);
    stick.x = D_800BFB50.x;
    stick.y = 0;
    stick.z = -D_800BFB50.y;
    transform_q12(&matrix, &stick, &stick);
    square_components(&stick, &squares);
    magnitude = squares.x + squares.y + squares.z;
    magnitude = (s32)sqrtf(magnitude);

    if (!state->waitForNeutral && magnitude > 70) {
        actor->angles.y = (heading_integer(0, 0, stick.z, stick.x) - 2048) & 0xFFF;
        state->animate = 1;
        state->finishOnWrap = 0;
        if (state->clip != state->run) {
            state->clip = state->run;
            state->frame = 0;
        }
        vector.x = 0;
        vector.y = actor->angles.y;
        vector.z = 0;
        euler_rotation_q12(&vector, &matrix);
        vector.x = 0;
        vector.y = 0;
        vector.z = -21 * 4096;
        transform_wide_q12(&matrix, &vector, &actor->velocity);
        state->pace = 2;
        state->idleTimer = 1350;
    } else if (!state->waitForNeutral && magnitude > 25) {
        actor->angles.y = (heading_integer(0, 0, stick.z, stick.x) - 2048) & 0xFFF;
        state->animate = 1;
        state->finishOnWrap = 0;
        if (state->clip != state->walk) {
            state->clip = state->walk;
            state->frame = 0;
        }
        vector.x = 0;
        vector.y = actor->angles.y;
        vector.z = 0;
        euler_rotation_q12(&vector, &matrix);
        vector.x = 0;
        vector.y = 0;
        vector.z = -8 * 4096;
        transform_q12(&matrix, &vector, &actor->velocity);
        state->pace = 1;
        state->idleTimer = 1350;
    } else {
        if (magnitude > 10) {
            if (!state->waitForNeutral) {
                actor->angles.y = (heading_integer(0, 0, stick.z, stick.x) - 2048) & 0xFFF;
            }
        } else {
            state->waitForNeutral = 0;
        }
        if (state->clip == state->run || state->clip == state->walk) {
            state->animate = 0;
            state->clip = NULL;
            state->finishOnWrap = 0;
            animation_apply_frame(actor, state->joints, state->rest, 0, NULL);
            state->steeringYaw = state->cameraYaw;
            actor->transformValid = 0;
        }
        actor->velocity.x = 0;
        actor->velocity.y = 0;
        actor->velocity.z = 0;
        state->pace = 0;
    }
}
