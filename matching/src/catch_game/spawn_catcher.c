#include "room_catch.h"
#include "room_motion.h"

extern const char gTossModelKey[], gTossClipKey[];

Catcher *spawn_catcher(CatchSettings *settings)
{
    RoomModel *model = resource_load_models(gResourceCatalog, settings->model);
    Catcher *catcher;
    CatchState *state;

    if (!model) {
        return NULL;
    }
    catcher = object_create(gRoomActorList, 8, (RoomUpdate)tick_catch_round,
                            filter_catch_contact, NULL, NULL,
                            sizeof(CatchState) + model->jointCount * sizeof(void *));
    if (!catcher) {
        return NULL;
    }
    state = &catcher->state;
    if (resource_populate_nodes(gResourceCatalog, &catcher->actor, model, state->joints, NULL) &&
        (state->idle = resource_load_commands(gResourceCatalog, settings->idle)) &&
        (state->rightCatch = resource_load_commands(gResourceCatalog, settings->rightCatch)) &&
        (state->leftCatch = resource_load_commands(gResourceCatalog, settings->leftCatch)) &&
        (state->eatBoth = resource_load_commands(gResourceCatalog, settings->eatBoth)) &&
        (state->eatRight = resource_load_commands(gResourceCatalog, settings->eatRight)) &&
        (state->eatLeft = resource_load_commands(gResourceCatalog, settings->eatLeft)) &&
        (state->headClip = resource_load_commands(gResourceCatalog, settings->headClip))) {
        state->camera = settings->camera;
        catcher->actor.position.x = state->center.x = settings->left.x + (settings->right.x - settings->left.x) / 2;
        catcher->actor.position.y = state->center.y = settings->left.y;
        catcher->actor.position.z = state->center.z = settings->left.z + (settings->right.z - settings->left.z) / 2;
        catcher->actor.angles = settings->angles;
        state->motion = 0;
        state->speed = 0;
        state->radius = distance_int3(&state->center, &settings->left);
        state->leftLimit = settings->left;
        state->rightLimit = settings->right;
        state->rightCount = 0;
        state->leftCount = 0;
        state->caughtRight = 0;
        state->caughtLeft = 0;
        state->headHit = 0;
        state->phase = 0;
        state->frame = 0;
        state->leftTop = state->joints[CATCH_LEFT_HAND];
        state->rightTop = state->joints[CATCH_RIGHT_HAND];
        state->player = settings->player;
        node_set_tree_flag(state->joints[CATCH_RIGHT_FIRST], 0);
        node_set_tree_flag(state->joints[CATCH_LEFT_FIRST], 0);
        animation_apply_frame(&catcher->actor, state->joints, state->idle, 0, NULL);
        object_compute_radius(&catcher->actor);
        if (!catcher->actor.transformsReady) {
            object_build_transforms(&catcher->actor);
        }
        state->leftHeight = state->joints[CATCH_LEFT_HAND]->transform.row[3][1] / 4096;
        state->rightHeight = state->joints[CATCH_RIGHT_HAND]->transform.row[3][1] / 4096;
        state->toss.position = settings->thrower->position;
        state->toss.angles = settings->thrower->angles;
        state->toss.left = settings->left;
        state->toss.right = settings->right;
        state->toss.lowPoint = settings->low->position;
        state->toss.highPoint = settings->high->position;
        state->toss.model = gTossModelKey;
        state->toss.clip = gTossClipKey;
        state->toss.catcher = &catcher->actor;
        catcher->actor.hidden = 1;
        return catcher;
    }
    object_destroy(&catcher->actor);
    return NULL;
}
