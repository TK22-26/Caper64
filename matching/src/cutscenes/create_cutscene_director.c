#include "room_cinema.h"
#include "room_script.h"

extern s32 gCutsceneActive;

CutsceneDirector *create_cutscene_director(Cutscene *scene)
{
    s32 failed = 0;
    CutsceneDirector *director;
    CutsceneDirectorState *state;
    RoomActor *actor;
    u32 i;

    director = object_create(gCutsceneDirectors, 14, (RoomUpdate)advance_cutscene_director,
                             NULL, NULL, NULL,
                             sizeof(CutsceneDirectorState) + scene->count * sizeof(void *));
    if (director) {
        object_pause_group(NULL, 12);
        object_pause_group(NULL, 4);
        state = &director->state;
        state->frame = state->phase = state->skipped = 0;
        if (gFadeFramesLeft) {
            state->skipped = 1;
        } else {
            gItemPreview->hidden = 1;
            gActorGroups[4]->hidden = 1;
            for (actor = gActorGroups[12]; actor; actor = actor->groupNext) {
                RoomScriptState *script = &((RoomScriptActor *)actor)->state;
                if (script->timer) {
                    actor->hidden = 1;
                    script->timer = 0;
                }
            }
        }
        state->scene = scene;
        state->savedCamera = gActiveCamera[0];
        state->camera = *gActiveCamera[0];
        gActiveCamera[0] = &state->camera;
        for (i = 0; !failed && i < scene->count; i++) {
            CutsceneTrack *track = (CutsceneTrack *)(scene->offsets[i] + (u32)scene);
            state->actors[i] = create_cutscene_actor(director, track);
            if (!state->actors[i]) {
                failed = 1;
            }
        }
        if (!failed) {
            gCutsceneActive = 1;
            return director;
        }
    }
    return NULL;
}
