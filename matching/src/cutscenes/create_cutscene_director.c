#include "room_cinema.h"
#include "room_script.h"

extern RoomActor *D_800B3288, *D_800BBA70[];
extern s32 D_800BAFF0;
void object_pause_group(RoomActor *except, s32 kind);

CutsceneDirector *create_cutscene_director(Cutscene *scene)
{
    s32 failed = 0;
    CutsceneDirector *director;
    CutsceneDirectorState *state;
    RoomActor *actor;
    u32 i;

    director = object_create(D_800C023C, 14, (RoomUpdate)advance_cutscene_director,
                             NULL, NULL, NULL,
                             sizeof(CutsceneDirectorState) + scene->count * sizeof(void *));
    if (director) {
        object_pause_group(NULL, 12);
        object_pause_group(NULL, 4);
        state = &director->state;
        state->frame = state->phase = state->skipped = 0;
        if (D_800B2E44) {
            state->skipped = 1;
        } else {
            D_800B3288->hidden = 1;
            D_800BBA70[4]->hidden = 1;
            for (actor = D_800BBA70[12]; actor; actor = actor->next) {
                RoomScriptState *script = &((RoomScriptActor *)actor)->state;
                if (script->timer) {
                    actor->hidden = 1;
                    script->timer = 0;
                }
            }
        }
        state->scene = scene;
        state->savedCamera = D_800C02C8[0];
        state->camera = *(Basis *)D_800C02C8[0];
        D_800C02C8[0] = &state->camera;
        for (i = 0; !failed && i < scene->count; i++) {
            CutsceneTrack *track = (CutsceneTrack *)(scene->offsets[i] + (u32)scene);
            state->actors[i] = create_cutscene_actor(director, track);
            if (!state->actors[i]) {
                failed = 1;
            }
        }
        if (!failed) {
            D_800BAFF0 = 1;
            return director;
        }
    }
    return NULL;
}
