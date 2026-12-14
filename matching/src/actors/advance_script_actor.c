#include "room_script.h"
#include "room_motion.h"

extern u32 D_800849B8[], D_800849C0;

s32 dispatch_script_contact(RoomActor *actor, RoomActor *other);
RoomActor *visit_object_groups(RoomActor *actor, u32 *groups, u32 count,
                               RoomContact handler, u32 *flags);
void object_update_motion(RoomActor *actor);
void move_script_actor(RoomActor *actor, RoomScriptState *state);
void play_actor_sound(RoomScriptActor *body, u16 effect);
void animation_seek_frame(void **joints, RoomClip *clip, u32 frame);
void plan_actor_turn(RoomActor *actor, RoomScriptState *state);

#define FINISH_ANIMATION() { \
    state->clip = NULL; \
    actor->transformValid = 0; \
    object_build_transforms(actor); \
    object_update_motion(actor); \
    actor->motionValid = 0; \
    object_update_motion(actor); \
}

#define TICK_ANIMATION() { \
    if (state->clip) { \
        if (state->step < 0) { \
            animation_seek_frame(state->joints, state->clip, state->frame); \
            actor->transformValid = 0; \
            if (--state->frame < 0) { \
                if (state->loop) { \
                    state->frame = state->clip->frameCount - 1; \
                } else { \
                    FINISH_ANIMATION(); \
                } \
            } \
        } else { \
            animation_apply_frame(actor, state->joints, state->clip, state->frame, \
                                  (void (*)(RoomActor *, u16))play_actor_sound); \
            actor->transformValid = 0; \
            if ((u32)(++state->frame) >= state->clip->frameCount) { \
                if (state->loop) { \
                    state->frame = 0; \
                } else { \
                    FINISH_ANIMATION(); \
                } \
            } \
        } \
    } \
}

#define UPDATE_HEADING(direction, rotation) { \
    if (state->turnFrames--) { \
        state->heading += state->turnVelocity; \
        actor->angles.y = state->heading / 4096; \
    } \
    direction.y = actor->angles.y; \
    direction.x = 0; \
    direction.z = 0; \
    euler_rotation_q12(&direction, &rotation); \
    direction.x = 0; \
    direction.y = 0; \
    direction.z = -state->range; \
    transform_wide_q12(&rotation, &direction, &actor->velocity); \
}

void advance_script_actor(RoomActor *actor, RoomScriptState *state)
{
    Float3 position;
    RoomPoint angles;
    /* One flag word is written. Its scratch area occupies eight bytes. */
    u32 flags[2];
    RoomPoint direction, target, result, step;
    Float3 vector;
    Basis rotation;
    RoomFloor *next;
    s32 turn, current, desired, delta;

    switch (state->mode) {
    case 0:
        if (state->script) {
            update_script(state->script, actor, state, 0, 0, state->floorId, NULL);
        }
        if (state->mode != 0) {
            break;
        }
        if (state->path.spline) {
            spline_position_and_angles(&state->path, &position, &angles);
            actor->transformValid = 0;
            actor->angles.y = angles.y;
            state->model->angles.x = angles.x;
            actor->position.x = (s32)position.x + state->origin.x;
            actor->position.y = (s32)position.y + state->origin.y;
            actor->position.z = (s32)position.z + state->origin.z;
            if (state->completed) {
                state->path.spline = NULL;
                FINISH_ANIMATION();
            } else {
                state->endReached = advance_spline_cursor(&state->path);
                if (state->endReached && !state->path.repeat) {
                    state->completed = 1;
                }
            }
        } else if (state->floor) {
            actor->velocity.x = actor->velocity.y = actor->velocity.z = 0;
            visit_object_groups(actor, D_800849B8, D_800849C0, dispatch_script_contact, flags);
            move_script_actor(actor, state);
        }
        TICK_ANIMATION();
        break;
    case 1:
        if (D_800BB014 != 3) {
            object_resume_all();
            sync_player_heading(D_800BBA80);
            state->mode = 0;
        }
        break;
    case 2:
        if (state->script) {
            update_script(state->script, actor, state, 0, 0, state->floorId, NULL);
        }
        if (state->mode != 2) {
            break;
        }
        switch (state->moveStage) {
        case 0:
            if (!state->moveDelay--) {
                if (state->rampFrames) {
                    state->range = 0;
                    state->moveStage = 1;
                    state->rangeStep = state->rangeLimit / state->rampFrames;
                } else {
                    state->moveStage = 2;
                }
            }
            break;
        case 1:
            if (!state->rampFrames--) {
                state->moveStage = 2;
                state->range = state->rangeLimit;
            } else {
                state->range += state->rangeStep;
            }
            /* Fall through - steer at partial speed. */
        case 2:
            visit_object_groups(actor, D_800849B8, D_800849C0, dispatch_script_contact, flags);
            move_script_actor(actor, state);
            if (!state->turnTimer--) {
                state->turnTimer = state->turnStep;
                if (state->targetDistance) {
                    direction.x = 0;
                    direction.y = state->targetAngle;
                    direction.z = 0;
                    euler_rotation_q12(&direction, &rotation);
                    target.x = 0;
                    target.y = 0;
                    target.z = state->targetDistance;
                    transform_q12(&rotation, &target, &target);
                    direction.x = 0;
                    direction.y = D_800BBA80->actor.angles.y;
                    direction.z = 0;
                    euler_rotation_q12(&direction, &rotation);
                    transform_q12(&rotation, &target, &target);
                    target.x += D_800BBA80->actor.position.x;
                    target.y += D_800BBA80->actor.position.y;
                    target.z += D_800BBA80->actor.position.z;
                } else {
                    target = D_800BBA80->actor.position;
                }
                if (find_actor_detour(state->floor, &actor->position, &target)) {
                    turn = -heading_integer(-actor->position.z, actor->position.x,
                                            -target.z, target.x);
                } else {
                    /* Probe a single step and turn toward the corrected endpoint. */
                    vector.x = target.x - actor->position.x;
                    vector.y = target.y - actor->position.y;
                    vector.z = target.z - actor->position.z;
                    normalize_float3(&vector, &vector);
                    step.x = vector.x * state->range;
                    step.y = 0;
                    step.z = vector.z * state->range;
                    move_on_triangle_mesh(D_800B2F70, state->floor, &next, &actor->position,
                                          &step, &result, state->targetStep, state->approach);
                    result.x = actor->position.x + result.x / 4096;
                    result.z = actor->position.z + result.z / 4096;
                    turn = -heading_integer(-actor->position.z, actor->position.x,
                                            -result.z, result.x);
                }
                desired = turn & 0xFFF;
                current = actor->angles.y & 0xFFF;
                delta = desired - current;
                turn = delta & 0xFFF;
                state->heading = current * 4096;
                state->turnFrames = state->speed;
                if (turn >= 2048) {
                    state->turnVelocity = -((4096 - turn) * 4096 / state->speed);
                } else {
                    state->turnVelocity = turn * 4096 / state->speed;
                }
            }
            UPDATE_HEADING(direction, rotation);
            break;
        }
        TICK_ANIMATION();
        break;
    case 3:
        break;
    case 4: {
        Basis approach;

        if (state->script) {
            update_script(state->script, actor, state, 0, 0, state->floorId, NULL);
        }
        if (state->mode != 4) {
            break;
        }
        visit_object_groups(actor, D_800849B8, D_800849C0, dispatch_script_contact, flags);
        move_script_actor(actor, state);
        if (!state->turnTimer--) {
            plan_actor_turn(actor, state);
        }
        UPDATE_HEADING(result, approach);
        TICK_ANIMATION();
        break;
    }
    }
}
