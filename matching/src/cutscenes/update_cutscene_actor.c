#include "room_cinema.h"

void update_cutscene_actor(CutsceneActor *actor)
{
    CutsceneState *state = &actor->state;
    s32 done;

    if (actor->actor.suspended) {
        return;
    }
    done = 0;
    while (!done) {
        if (state->phase == 1 || (state->phase == 15 && state->action != 5)) {
            execute_cutscene_track(&actor->actor, state);
        } else {
            done = !advance_cutscene_track(&actor->actor, state);
        }
    }
    if (state->shadow) {
        update_cutscene_shadow(&actor->actor, state);
    }
}
