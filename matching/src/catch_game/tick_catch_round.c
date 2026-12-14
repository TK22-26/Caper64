#include "room_catch.h"
#include "room_lighting.h"
#include "room_script.h"
#include "room_motion.h"
#include "sdk/controllers.h"
#include "scene_query.h"
#include "sequence/playback.h"

extern PadInput gPad;
enum { PAD_LEFT = 0x200, PAD_RIGHT = 0x100, PAD_TURN = PAD_LEFT | PAD_RIGHT };

enum {
    ROUND_FRAMES = 450,
    RIGHT_TOP = CATCH_RIGHT_FIRST + CATCH_STACK_LIMIT - 1,
    LEFT_TOP = CATCH_LEFT_FIRST + CATCH_STACK_LIMIT - 1
};

extern Basis gCatchView;
extern RoomActor *gFallingPropHead;
extern s32 gCatchIntroTimer, gCatchTimer;
extern u32 gCatchContactGroups[], gCatchContactGroupCount;

#define POSE(clip, frame) { \
    animation_apply_frame(actor, state->joints, state->clip, state->frame, NULL); \
    actor->transformsReady = 0; \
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

    if (actor->parent) {
        return;
    }
    switch (state->phase) {
    case 0:
        if (gFadeFramesLeft) {
            break;
        }
        gPlayer->actor.hidden = 1;
        update_listener_position(&state->camera->eye);
        oriented_camera_pose_q12(&gCatchView, &state->camera->eye,
                                 &state->camera->target, &state->camera->up);
        change_clip_planes(state->camera->fieldOfView, state->camera->nearClip,
                           state->camera->farClip, gRoomViewport);
        update_listener_orientation(&gCatchView);
        gBackgroundRed = state->camera->background[0];
        gBackgroundGreen = state->camera->background[1];
        gBackgroundBlue = state->camera->background[2];
        gFogStart = state->camera->fogRange;
        gFogEnd = state->camera->fogDistance;
        gEnvironmentRed = state->camera->fog[0];
        gEnvironmentGreen = state->camera->fog[1];
        gEnvironmentBlue = state->camera->fog[2];
        SET_LIGHT_COLOR(gSceneLighting.ambient, state->camera->ambient);
        SET_LIGHT_COLOR(gSceneLighting.lights[0].color, state->camera->color[0]);
        SET_LIGHT_DIRECTION(gSceneLighting.lights[0], state->camera->direction[0]);
        SET_LIGHT_COLOR(gSceneLighting.lights[1].color, state->camera->color[1]);
        SET_LIGHT_DIRECTION(gSceneLighting.lights[1], state->camera->direction[1]);
        SET_LIGHT_COLOR(gSceneLighting.lights[2].color, state->camera->color[2]);
        SET_LIGHT_DIRECTION(gSceneLighting.lights[2], state->camera->direction[2]);
        gActiveCamera[0] = &gCatchView;

        state->target = spawn_prop_toss(&state->toss);
        actor->hidden = 0;
        gItemPreview->hidden = 1;
        for (item = gActorGroups[12]; item; item = item->groupNext) {
            RoomScriptState *script = &((RoomScriptActor *)item)->state;

            if (script->timer) {
                item->hidden = 1;
                script->timer = 0;
            }
        }
        gFadeFramesLeft = 12;
        gFadeAlphaQ16 = 0xFF0000;
        gFadeRed = 0;
        gFadeGreen = 0;
        gFadeBlue = 0;
        gFadeAlpha = 0;
        gFadeStepQ16 = -gFadeAlphaQ16 / gFadeFramesLeft;
        state->phase = 1;
        break;
    case 1:
        if (!gFadeFramesLeft) {
            gHudMode = 1;
            gCatchIntroTimer = 20;
            gCatchTimer = ROUND_FRAMES;
            play_sound_effect(NULL, 0x87, 0, 4096);
            state->phase = 2;
        }
        break;
    case 2:
        if (--gCatchIntroTimer == 0) {
            gCatchSongHandle = music_start_song(gCatchSongData);
            gCatchTimer = ROUND_FRAMES;
            state->phase = 3;
            enable_prop_toss(state->target);
            gCatchIntroTimer = 1;
        }
        break;
    case 3:
        if (gCatchTimer == ROUND_FRAMES - 20) {
            gCatchIntroTimer = 0;
        }
        visit_object_groups(actor, gCatchContactGroups, gCatchContactGroupCount, filter_catch_contact, &flags);

        if (abs(gPad.x) > 8) {
            angles.x = 0;
            angles.y = actor->angles.y;
            angles.z = 0;
            euler_rotation_q12(&angles, &matrix);
            point.x = gPad.x / 4;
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
            } else if (gPad.x >= 0) {
                actor->position = state->rightLimit;
            } else {
                actor->position = state->leftLimit;
            }
            actor->transformsReady = 0;
        }
        if (gPad.buttons & PAD_TURN) {
            if (gPad.buttons & PAD_LEFT) {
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
            } else if (gPad.buttons & PAD_RIGHT) {
                actor->position = state->rightLimit;
            } else {
                actor->position = state->leftLimit;
            }
            actor->transformsReady = 0;
        }
        REACTION(caughtRight, rightCatch, rightFrame);
        REACTION(caughtLeft, leftCatch, leftFrame);
        REACTION(headHit, headClip, headFrame);

        if (state->frame >= ROUND_FRAMES) {
            if (!gFallingPropHead) {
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
            gCatchTimer--;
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
        if (!gFadeFramesLeft) {
            finish_catch_round(actor, state);
        }
        break;
    }
}
