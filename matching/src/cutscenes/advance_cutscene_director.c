#include "room_cinema.h"
#include "room_script.h"
#include "room_runtime.h"
#include "sdk/controllers.h"
#include "sequence/playback.h"

extern s32 gCutsceneActive, gFadeStepQ16;
extern u8 gFadeAlpha, gFadeBlue, gFadeGreen, gFadeRed;
extern PadInput gPad, gPrevPad;

void advance_cutscene_director(CutsceneDirector *director)
{
    CutsceneDirectorState *state = &director->state;
    CutsceneState *track;
    RoomActor *actor;
    u32 i;
    s32 finished, synchronized;
    RoomPoint angles;
    Float3 position;

    if (director->actor.parent) {
        return;
    }
    synchronized = finished = 1;
    if (state->skipped && !gFadeFramesLeft) {
        gActorGroups[4]->hidden = 1;
        gItemPreview->hidden = 1;
        for (actor = gActorGroups[12]; actor; actor = actor->groupNext) {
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
        gPlayer->actor.hidden = 0;
        gItemPreview->hidden = 0;
        object_resume_all();
        sync_player_heading(gPlayer);
        for (i = 0; i < state->scene->count; i++) {
            object_destroy(state->actors[i]);
        }
        gCutsceneActive = 0;
        gCutsceneTrackReady = 0;
        if (gDemoActive) {
            gDemoActive = 0;
            gLoadSaveRequested = 0;
            gExitRoom = 1;
            gExitEpisode = 1;
            gReturnToTitle = 1;
            gStopObjectUpdates = 1;
        }
        object_destroy(director);
        return;
    }

    if (!state->frame && !gDemoActive &&
        (gPad.buttons & 0x1000) && !(gPrevPad.buttons & 0x1000)) {
        state->frame = 1;
        gHudMode = 0;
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
        if (gFadeAlpha != 255) {
            gFadeFramesLeft = 12;
            gFadeRed = gFadeGreen = gFadeBlue = 0;
            gFadeStepQ16 = ((255 - gFadeAlpha) << 16) / gFadeFramesLeft;
        } else {
            gFadeFramesLeft = 0;
        }
    }
}
