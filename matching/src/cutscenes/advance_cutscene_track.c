#include "room_cinema.h"
#include "room_actions.h"
#include "sdk/controllers.h"
#include "sequence/playback.h"

extern PadInput gPad, gPrevPad;
extern void *gItemTextDirectory;

#define TICK_ANIMATION(clearTransform) { \
    if (state->clip) { \
        if (state->speed < 0) { \
            animation_seek_frame(state->joints, state->clip, state->frame); \
            if (clearTransform) { \
                actor->transformsReady = 0; \
            } \
            if (--state->frame < 0) { \
                if (state->loop) { \
                    state->frame = state->clip->frameCount - 1; \
                } else { \
                    state->phase = TRACK_READY; \
                    ready = 1; \
                    state->clip = NULL; \
                } \
            } \
        } else { \
            animation_apply_frame(actor, state->joints, state->clip, state->frame, \
                                  (void (*)(RoomActor *, u16))play_cutscene_sound); \
            actor->transformsReady = 0; \
            if ((u32)(++state->frame) >= state->clip->frameCount) { \
                if (state->loop) { \
                    state->frame = 0; \
                } else { \
                    state->phase = TRACK_READY; \
                    ready = 1; \
                    state->clip = NULL; \
                } \
            } \
        } \
    } \
}

#define MOVE_ITEM() { \
    state->item->actor.position.x += state->itemStep.x / 4096; \
    state->item->actor.position.y += state->itemStep.y / 4096; \
    state->item->actor.position.z += state->itemStep.z / 4096; \
    state->item->actor.transformsReady = 0; \
    state->itemFrames--; \
}

/* A nonzero result lets the actor run the next command in this tick. */
s32 advance_cutscene_track(RoomActor *actor, CutsceneState *state)
{
    s32 ready = 0;
    s32 height;
    RoomPoint angles;
    Float3 position;

    switch (state->phase) {
    case TRACK_PLAY:
        TICK_ANIMATION(1);
        break;
    case TRACK_WALK:
        if (state->walkFrames > 0) {
            state->walkFrames--;
            state->fixedPosition.x += actor->velocity.x;
            state->fixedPosition.y += actor->velocity.y;
            state->fixedPosition.z += actor->velocity.z;
            actor->position.x = state->fixedPosition.x / 4096;
            actor->position.y = state->fixedPosition.y / 4096;
            actor->position.z = state->fixedPosition.z / 4096;
            actor->transformsReady = 0;
            TICK_ANIMATION(0);
        } else {
            state->phase = TRACK_READY;
            ready = 1;
        }
        break;
    case TRACK_HOLD:
        if (state->counter) {
            state->counter--;
        } else {
            state->phase = TRACK_READY;
            ready = 1;
        }
        break;
    case TRACK_FADE:
        if (!gFadeFramesLeft) {
            state->phase = TRACK_READY;
            ready = 1;
        }
        break;
    case TRACK_WAIT_FADE:
        if (!gFadeFramesLeft) {
            state->phase = TRACK_READY;
            gCutsceneTrackReady = 1;
        }
        break;
    case TRACK_ZOOM:
        if (state->zoomFrames) {
            state->zoomFrames--;
            state->viewHeight += state->zoomStep;
            height = state->viewHeight / 65536;
            initialize_perspective(gRoomViewport[0].fieldOfView, 320 * 4096 / height,
                                   gRoomViewport[0].nearClip, gRoomViewport[0].farClip,
                                   480, height, 0, (240 - height) / 2, gRoomViewport);
        } else {
            state->phase = TRACK_READY;
            ready = 1;
        }
        break;
    case TRACK_DIALOG:
        if (gHudMode != 3) {
            state->phase = TRACK_READY;
            ready = 1;
        }
        break;
    case TRACK_PATH:
        if (state->path.spline) {
            spline_position_and_angles(&state->path, &position, &angles);
            if (state->path.yaw) {
                actor->angles.y = angles.y;
            }
            if (state->path.pitch) {
                state->model->rotation.x = angles.x;
            }
            actor->position.x = (s32)position.x + state->origin.x;
            actor->position.y = (s32)position.y + state->origin.y;
            actor->position.z = (s32)position.z + state->origin.z;
            actor->transformsReady = 0;
            if (state->finishPath) {
                state->finishPath = 0;
                state->path.spline = NULL;
                state->clip = NULL;
                state->phase = TRACK_READY;
                ready = 1;
            } else {
                state->endReached = advance_spline_cursor(&state->path);
                if (state->endReached) {
                    state->finishPath = 1;
                } else if (state->path.direction > 0) {
                    if (state->path.segment >= state->lastPoint &&
                        (state->path.segment != state->lastPoint ||
                         state->path.parameter >= state->lastParameter)) {
                        state->endReached = 1;
                        state->finishPath = 1;
                    }
                } else {
                    if (state->path.segment <= state->lastPoint &&
                        (state->path.segment != state->lastPoint ||
                         state->path.parameter <= state->lastParameter)) {
                        state->endReached = 1;
                        state->finishPath = 1;
                    }
                }
            }
        }
        TICK_ANIMATION(0);
        break;
    case TRACK_AUDIO:
        if (!music_count_handle((s32)state->sound)) {
            state->phase = TRACK_READY;
            ready = 1;
        }
        break;
    case TRACK_ITEM:
        switch (state->action) {
        case 2:
            if (state->itemFrames) {
                MOVE_ITEM();
            } else {
                state->action = 3;
                state->itemFrames = 450;
                gHudMode = 2;
                gHudMessageTable = gItemTextDirectory;
            }
            break;
        case 3:
            if (state->itemFrames) {
                state->item->actor.angles.y += 100;
                state->item->actor.transformsReady = 0;
                state->itemFrames--;
                if ((gPad.buttons & 0x8000) && !(gPrevPad.buttons & 0x8000)) {
                    state->itemFrames = 0;
                }
            } else {
                state->action = 4;
                state->itemFrames = 6;
                state->itemStep.x = (state->recipient->actor.position.x -
                                     state->item->actor.position.x) * 4096 / 6;
                state->itemStep.y = (state->recipient->actor.position.y +
                                     (s32)state->recipient->actor.radius / 2 -
                                     state->item->actor.position.y) * 4096 / 6;
                state->itemStep.z = (state->recipient->actor.position.z -
                                     state->item->actor.position.z) * 4096 / 6;
                gHudMode = 0;
            }
            break;
        case 4:
            if (state->itemFrames) {
                MOVE_ITEM();
            } else {
                state->phase = TRACK_READY;
                ready = 1;
                object_destroy(state->item);
                state->item = NULL;
            }
            break;
        }
        break;
    case TRACK_SKIP:
        if (state->action == 5) {
            if (!gFadeFramesLeft) {
                actor->position.x = state->origin.x;
                actor->position.y = state->origin.y;
                actor->position.z = state->origin.z;
                actor->transformsReady = 0;
                ready = 1;
                state->action = 0;
            }
        } else {
            ready = 1;
        }
        break;
    case TRACK_LOOP:
        TICK_ANIMATION(1);
        break;
    }
    return ready;
}
