#include "room_cinema.h"
#include "room_script.h"
#include "room_runtime.h"
#include "sdk/controllers.h"

extern RoomActor *D_800B3288, *D_800BBA70[];
extern s32 D_800BAFF0, D_800BB098;
extern u8 D_800BFB68, D_800BB16C, D_800C0BA2, D_800BAFE0;
extern PadInput D_800BFB50, D_800BAFC0;

void advance_cutscene_director(CutsceneDirector *director)
{
    CutsceneDirectorState *state = &director->state;
    CutsceneState *track;
    RoomActor *actor;
    u32 i;
    s32 finished, synchronized;
    RoomPoint angles;
    Float3 position;

    if (director->actor.suspended) {
        return;
    }
    synchronized = finished = 1;
    if (state->skipped && !D_800B2E44) {
        D_800BBA70[4]->hidden = 1;
        D_800B3288->hidden = 1;
        for (actor = D_800BBA70[12]; actor; actor = actor->next) {
            RoomScriptState *script = &((RoomScriptActor *)actor)->state;
            if (script->timer) {
                actor->hidden = 1;
                script->timer = 0;
            }
        }
        state->skipped = 0;
    }

    /* A looping track can stay active through both a sync point and the end. */
    for (i = 0; i < state->scene->count; i++) {
        track = &state->actors[i]->state;
        finished &= (track->phase == TRACK_DONE) | (track->phase == TRACK_LOOP);
        synchronized &= (track->phase == TRACK_SYNC) | (track->phase == TRACK_LOOP);
    }
    if (synchronized) {
        for (i = 0; i < state->scene->count; i++) {
            track = &state->actors[i]->state;
            if (track->phase != TRACK_LOOP) {
                track->phase = TRACK_READY;
            }
        }
    }
    if (finished) {
        D_800BBA80->actor.hidden = 0;
        D_800B3288->hidden = 0;
        object_resume_all();
        sync_player_heading(D_800BBA80);
        for (i = 0; i < state->scene->count; i++) {
            object_destroy(state->actors[i]);
        }
        D_800BAFF0 = 0;
        D_800C15C8 = 0;
        if (D_800BB4C8) {
            D_800BB4C8 = 0;
            D_800BB0B4 = 0;
            D_800BFB88 = 1;
            D_800BBB0C = 1;
            D_800BB0E8 = 1;
            D_800BFDA8 = 1;
        }
        object_destroy(director);
        return;
    }

    if (!state->frame && !D_800BB4C8 &&
        (D_800BFB50.buttons & 0x1000) && !(D_800BAFC0.buttons & 0x1000)) {
        state->frame = 1;
        D_800BB014 = 0;
        for (i = 0; i < state->scene->count; i++) {
            track = &state->actors[i]->state;
            if (track->phase == TRACK_PATH) {
                Spline *path = track->path.spline;
                if (!(path->flags & 1) && track->lastPoint >= path->count - 2) {
                    track->lastPoint = path->count - 3;
                }
                initialize_spline_cursor(&track->path, track->path.spline, track->lastPoint, track->lastParameter,
                                         track->path.direction, 0, track->path.speed,
                                         track->path.pitch, track->path.yaw);
                spline_position_and_angles(&track->path, &position, &angles);
                state->actors[i]->actor.angles.y = angles.y;
                track->origin.x = (s32)position.x + track->origin.x;
                track->origin.y = (s32)position.y + track->origin.y;
                track->origin.z = (s32)position.z + track->origin.z;
            } else {
                track->origin.x = state->actors[i]->actor.position.x;
                track->origin.y = state->actors[i]->actor.position.y;
                track->origin.z = state->actors[i]->actor.position.z;
            }
            track->phase = TRACK_SKIP;
            track->action = 5;
            if (track->sound) {
                music_stop_handle((s32)track->sound, 0);
            }
            if (track->soundHandle) {
                music_stop_handle(track->soundHandle, 0);
            }
        }
        if (D_800BFB68 != 255) {
            D_800B2E44 = 12;
            D_800BAFE0 = D_800C0BA2 = D_800BB16C = 0;
            D_800BB098 = ((255 - D_800BFB68) << 16) / D_800B2E44;
        } else {
            D_800B2E44 = 0;
        }
    }
}
