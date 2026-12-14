#include "room_steering.h"

void steer_tank(RoomActor *actor, RoomPlayerState *state)
{
    /* Both otherwise-unused analog vectors are needed to keep the retail stack offsets. */
    RoomPoint squares, stick, vector;
    Basis matrix;
    s32 turn;

    (void)squares;
    (void)stick;
    if (gPad.buttons & (PAD_UP | PAD_DOWN | PAD_TURN)) {
        if (gPad.buttons & PAD_UP) {
            vector.x = 0;
            vector.y = actor->angles.y;
            vector.z = 0;
            euler_rotation_q12(&vector, &matrix);
            state->animate = 1;
            state->finishOnWrap = 0;
            if (state->clip != state->run) {
                state->clip = state->run;
                state->frame = 0;
            }
            vector.x = 0;
            vector.y = 0;
            vector.z = -21 * 4096;
            transform_wide_q12(&matrix, &vector, &actor->velocity);
            state->pace = 2;
            state->idleTimer = 1350;
        } else if (gPad.buttons & PAD_DOWN) {
            vector.x = 0;
            vector.y = actor->angles.y;
            vector.z = 0;
            euler_rotation_q12(&vector, &matrix);
            state->animate = 1;
            state->finishOnWrap = 0;
            if (state->clip != state->reverse) {
                state->clip = state->reverse;
                state->frame = 0;
            }
            vector.x = 0;
            vector.y = 0;
            vector.z = 8 * 4096;
            transform_q12(&matrix, &vector, &actor->velocity);
            state->pace = 1;
            state->idleTimer = 1350;
        } else if (!(gPad.buttons & PAD_TURN)) {
            if (state->clip == state->run || state->clip == state->walk || state->clip == state->reverse) {
                state->animate = 0;
                state->clip = NULL;
                state->finishOnWrap = 0;
                animation_apply_frame(actor, state->joints, state->rest, 0, NULL);
                state->steeringYaw = state->cameraYaw;
                actor->transformsReady = 0;
            }
            actor->velocity.x = 0;
            actor->velocity.y = 0;
            actor->velocity.z = 0;
            state->pace = 0;
        }
        if (gPad.buttons & PAD_TURN) {
            if (state->clip != state->run && state->clip != state->walk && state->clip != state->reverse) {
                state->animate = 1;
                state->finishOnWrap = 0;
                if (state->clip != state->walk) {
                    state->clip = state->walk;
                    state->frame = 0;
                }
            }
            turn = 50;
            if (state->clip == state->run) {
                turn /= 2;
            }
            if (gPad.buttons & PAD_LEFT) {
                turn = -turn;
            }
            actor->angles.y -= turn;
        }
    } else {
        if (gPad.y > 15) {
            vector.x = 0;
            vector.y = actor->angles.y;
            vector.z = 0;
            euler_rotation_q12(&vector, &matrix);
            if (gPad.y > 60) {
                state->animate = 1;
                state->finishOnWrap = 0;
                if (state->clip != state->run) {
                    state->clip = state->run;
                    state->frame = 0;
                }
                vector.x = 0;
                vector.y = 0;
                vector.z = -21 * 4096;
                transform_wide_q12(&matrix, &vector, &actor->velocity);
                state->pace = 2;
                state->idleTimer = 1350;
            } else {
                state->animate = 1;
                state->finishOnWrap = 0;
                if (state->clip != state->walk) {
                    state->clip = state->walk;
                    state->frame = 0;
                }
                vector.x = 0;
                vector.y = 0;
                vector.z = -8 * 4096;
                transform_q12(&matrix, &vector, &actor->velocity);
                state->pace = 1;
                state->idleTimer = 1350;
            }
        } else if (gPad.y < -15) {
            vector.x = 0;
            vector.y = actor->angles.y;
            vector.z = 0;
            euler_rotation_q12(&vector, &matrix);
            state->animate = 1;
            state->finishOnWrap = 0;
            if (state->clip != state->reverse) {
                state->clip = state->reverse;
                state->frame = 0;
            }
            vector.x = 0;
            vector.y = 0;
            vector.z = 8 * 4096;
            transform_q12(&matrix, &vector, &actor->velocity);
            state->pace = 1;
            state->idleTimer = 1350;
        } else if (abs(gPad.x) <= 20) {
            if (state->clip == state->run || state->clip == state->walk || state->clip == state->reverse) {
                state->animate = 0;
                state->clip = NULL;
                state->finishOnWrap = 0;
                animation_apply_frame(actor, state->joints, state->rest, 0, NULL);
                state->steeringYaw = state->cameraYaw;
                actor->transformsReady = 0;
            }
            actor->velocity.x = 0;
            actor->velocity.y = 0;
            actor->velocity.z = 0;
            state->pace = 0;
        }
        if (abs(gPad.x) > 20) {
            if (state->clip != state->run && state->clip != state->walk && state->clip != state->reverse) {
                state->animate = 1;
                state->finishOnWrap = 0;
                if (state->clip != state->walk) {
                    state->clip = state->walk;
                    state->frame = 0;
                }
            }
            turn = 30;
            if (abs(gPad.x) > 50) {
                turn = 70;
            }
            if (state->clip == state->run) {
                turn /= 2;
            }
            if (gPad.x < 0) {
                turn = -turn;
            }
            actor->angles.y -= turn;
        }
    }
}
