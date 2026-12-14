#include "room_catch.h"
#include "room_lighting.h"
#include "room_script.h"
#include "room_motion.h"
#include "sdk/controllers.h"

extern PadInput D_800BFB50;
enum { PAD_LEFT = 0x200, PAD_RIGHT = 0x100, PAD_TURN = PAD_LEFT | PAD_RIGHT };

enum {
    ROUND_FRAMES = 450,
    RIGHT_TOP = CATCH_RIGHT_FIRST + CATCH_STACK_LIMIT - 1,
    LEFT_TOP = CATCH_LEFT_FIRST + CATCH_STACK_LIMIT - 1
};

extern Basis D_80094DE0;
extern RoomActor *D_800BBA70[], *D_800BBA98;
extern s32 D_800BAF78, D_800BBA10;
extern u32 D_800849A4[], D_800849A8;

RoomActor *visit_object_groups(RoomActor *actor, u32 *groups, u32 count,
                               RoomContact handler, u32 *flags);
void enable_prop_toss(ThrowingActor *self);
void disable_prop_toss(ThrowingActor *self);
void begin_courage_boost(void);
s32 abs(s32 value);
s32 music_count_handle(s32 handle);
void begin_catch_fade(RoomActor *actor, CatchState *state);
void finish_catch_round(RoomActor *actor, CatchState *state);

#define POSE(clip, frame) { \
    animation_apply_frame(actor, (void **)state->joints, state->clip, state->frame, NULL); \
    actor->transformValid = 0; \
}

#define REACTION(active, clip, frame) { \
    if (state->active) { \
        POSE(clip, frame); \
        state->frame++; \
        if ((u32)state->frame >= state->clip->frameCount) { \
            state->frame = 0; \
            state->active = 0; \
        } \
    } \
}

/* An eaten piece turns invisible on the first of its two animation frames. */
#define EAT_PIECE(top, elapsed) { \
    piece = (elapsed) / 2; \
    if (piece < CATCH_STACK_LIMIT) { \
        if (state->joints[(top) - piece]->flags & 0x10) { \
            if (adjust_player_courage(1) && !music_count_handle(state->rewardSound)) { \
                state->rewardSound = play_sound_effect(actor, 0x3A, 0, 4096); \
            } \
            if (!music_count_handle(state->biteSound)) { \
                state->biteSound = play_sound_effect(actor, 0x38, 0, 4096); \
            } \
        } \
        node_set_flag(state->joints[(top) - piece], 0); \
    } \
}

void tick_catch_round(Catcher *catcher)
{
    RoomActor *actor = &catcher->actor;
    CatchState *state = &catcher->state;
    RoomActor *item;
    RoomPoint point, angles;
    Basis matrix;
    u32 flags;
    s32 piece;

    if (actor->suspended) {
        return;
    }
    switch (state->phase) {
    case 0:
        if (D_800B2E44) {
            break;
        }
        D_800BBA80->actor.hidden = 1;
        update_listener_position(&state->camera->eye);
        oriented_camera_pose_q12(&D_80094DE0, &state->camera->eye,
                                 &state->camera->target, &state->camera->up);
        change_clip_planes(state->camera->fieldOfView, state->camera->nearClip,
                           state->camera->farClip, D_800BB7F0);
        update_listener_orientation(&D_80094DE0);
        D_800B328C = state->camera->background[0];
        D_800C02C0 = state->camera->background[1];
        D_800B329C = state->camera->background[2];
        D_800BB000 = state->camera->fogRange;
        D_800B2FD0 = state->camera->fogDistance;
        D_800C15D0 = state->camera->fog[0];
        D_800BAFEC = state->camera->fog[1];
        D_800BB0B1 = state->camera->fog[2];
        SET_LIGHT_COLOR(D_800849D0.ambient, state->camera->ambient);
        SET_LIGHT_COLOR(D_800849D0.lights[0].color, state->camera->color[0]);
        SET_LIGHT_DIRECTION(D_800849D0.lights[0], state->camera->direction[0]);
        SET_LIGHT_COLOR(D_800849D0.lights[1].color, state->camera->color[1]);
        SET_LIGHT_DIRECTION(D_800849D0.lights[1], state->camera->direction[1]);
        SET_LIGHT_COLOR(D_800849D0.lights[2].color, state->camera->color[2]);
        SET_LIGHT_DIRECTION(D_800849D0.lights[2], state->camera->direction[2]);
        D_800C02C8[0] = &D_80094DE0;

        state->target = spawn_prop_toss(&state->toss);
        actor->hidden = 0;
        D_800B3288->hidden = 1;
        for (item = D_800BBA70[12]; item; item = item->next) {
            RoomScriptState *script = &((RoomScriptActor *)item)->state;

            if (script->timer) {
                item->hidden = 1;
                script->timer = 0;
            }
        }
        D_800B2E44 = 12;
        D_800B2FC4 = 0xFF0000;
        D_800BAFE0 = 0;
        D_800C0BA2 = 0;
        D_800BB16C = 0;
        D_800BFB68 = 0;
        D_800BB098 = -D_800B2FC4 / D_800B2E44;
        state->phase = 1;
        break;
    case 1:
        if (!D_800B2E44) {
            D_800BB014 = 1;
            D_800BAF78 = 20;
            D_800BBA10 = ROUND_FRAMES;
            play_sound_effect(NULL, 0x87, 0, 4096);
            state->phase = 2;
        }
        break;
    case 2:
        if (--D_800BAF78 == 0) {
            D_800C06C0 = music_start_song(D_800C15AC);
            D_800BBA10 = ROUND_FRAMES;
            state->phase = 3;
            enable_prop_toss(state->target);
            D_800BAF78 = 1;
        }
        break;
    case 3:
        if (D_800BBA10 == ROUND_FRAMES - 20) {
            D_800BAF78 = 0;
        }
        visit_object_groups(actor, D_800849A4, D_800849A8, filter_catch_contact, &flags);

        if (abs(D_800BFB50.x) > 8) {
            angles.x = 0;
            angles.y = actor->angles.y;
            angles.z = 0;
            euler_rotation_q12(&angles, &matrix);
            point.x = D_800BFB50.x / 4;
            point.y = 0;
            point.z = 0;
            transform_q12(&matrix, &point, &point);
            point.x = actor->position.x + point.x;
            point.y = actor->position.y + point.y;
            point.z = actor->position.z + point.z;
            if ((u32)distance_int3(&state->center, &point) < state->radius) {
                actor->position.x = point.x;
                actor->position.y = point.y;
                actor->position.z = point.z;
            } else if (D_800BFB50.x >= 0) {
                actor->position = state->rightLimit;
            } else {
                actor->position = state->leftLimit;
            }
            actor->transformValid = 0;
        }
        if (D_800BFB50.buttons & PAD_TURN) {
            if (D_800BFB50.buttons & PAD_LEFT) {
                if (state->motion > 0) {
                    state->speed = 0;
                    state->motion = 0;
                }
                state->motion -= 2 * 4096;
                if (state->motion < -4 * 4096) {
                    state->motion = -4 * 4096;
                }
            } else {
                if (state->motion < 0) {
                    state->speed = 0;
                    state->motion = 0;
                }
                state->motion += 2 * 4096;
                if (state->motion > 4 * 4096) {
                    state->motion = 4 * 4096;
                }
            }
            state->speed += state->motion;
            if (state->speed > 20 * 4096) {
                state->speed = 20 * 4096;
            }
            if (state->speed < -20 * 4096) {
                state->speed = -20 * 4096;
            }
            angles.x = 0;
            angles.y = actor->angles.y;
            angles.z = 0;
            euler_rotation_q12(&angles, &matrix);
            point.x = state->speed;
            point.y = 0;
            point.z = 0;
            transform_q12(&matrix, &point, &point);
            point.x = actor->position.x + point.x / 4096;
            point.y = actor->position.y + point.y / 4096;
            point.z = actor->position.z + point.z / 4096;
            if ((u32)distance_int3(&state->center, &point) < state->radius) {
                actor->position.x = point.x;
                actor->position.y = point.y;
                actor->position.z = point.z;
            } else if (D_800BFB50.buttons & PAD_RIGHT) {
                actor->position = state->rightLimit;
            } else {
                actor->position = state->leftLimit;
            }
            actor->transformValid = 0;
        }
        REACTION(caughtRight, rightCatch, rightFrame);
        REACTION(caughtLeft, leftCatch, leftFrame);
        REACTION(headHit, headClip, headFrame);

        if (state->frame >= ROUND_FRAMES) {
            if (!D_800BBA98) {
                if (state->leftCount >= CATCH_STACK_LIMIT && state->rightCount >= CATCH_STACK_LIMIT) {
                    begin_courage_boost();
                }
                state->rewardSound = 0;
                state->biteSound = 0;
                if (state->leftCount) {
                    if (state->rightCount) {
                        state->leftFrame = 0;
                        state->phase = 7;
                    } else {
                        state->phase = 5;
                        state->leftFrame = 0;
                    }
                } else if (state->rightCount) {
                    state->phase = 6;
                    state->rightFrame = 0;
                } else {
                    state->phase = 8;
                    state->rewardSound = play_sound_effect(actor, 0x7C, 0, 4096);
                }
            }
        } else {
            state->frame++;
            D_800BBA10--;
            if (state->frame >= ROUND_FRAMES) {
                disable_prop_toss(state->target);
            }
        }
        break;
    case 4:
        break;
    case 7:
        POSE(eatBoth, leftFrame);
        state->leftFrame++;
        if (state->leftFrame >= 114 && state->leftFrame <= 144) {
            EAT_PIECE(RIGHT_TOP, state->leftFrame - 114);
        } else if (state->leftFrame >= 54 && state->leftFrame <= 84) {
            EAT_PIECE(LEFT_TOP, state->leftFrame - 54);
        }
        if ((u32)state->leftFrame >= state->eatBoth->frameCount) {
            begin_catch_fade(actor, state);
        }
        break;
    case 5:
        POSE(eatLeft, leftFrame);
        state->leftFrame++;
        if (state->leftFrame >= 54) {
            EAT_PIECE(LEFT_TOP, state->leftFrame - 54);
        }
        if ((u32)state->leftFrame >= state->eatLeft->frameCount) {
            begin_catch_fade(actor, state);
        }
        break;
    case 6:
        POSE(eatRight, rightFrame);
        state->rightFrame++;
        if (state->rightFrame >= 24) {
            EAT_PIECE(RIGHT_TOP, state->rightFrame - 24);
        }
        if ((u32)state->rightFrame >= state->eatRight->frameCount) {
            begin_catch_fade(actor, state);
        }
        break;
    case 8:
        if (!music_count_handle(state->rewardSound)) {
            begin_catch_fade(actor, state);
        }
        break;
    case 9:
        if (!D_800B2E44) {
            finish_catch_round(actor, state);
        }
        break;
    }
}
