#include "props.h"

ThrowingActor *spawn_prop_toss(TossSetup *setup) {
    RoomModel *model;
    ThrowingActor *thrower;
    TossState *state;

    model = resource_load_models(gResourceCatalog, setup->model);
    if (model != NULL) {
        thrower = object_create(gRoomActorList, 9, tick_prop_toss, on_toss_contact,
                                NULL, NULL, sizeof(TossState) + model->jointCount * sizeof(RoomNode *));
        if (thrower != NULL) {
            state = &thrower->state;
            if (resource_populate_nodes(gResourceCatalog, &thrower->actor, model, state->joints, NULL)) {
                state->clip = resource_load_commands(gResourceCatalog, setup->clip);
                if (state->clip != NULL) {
                    thrower->actor.position = setup->position;
                    thrower->actor.angles = setup->angles;
                    state->left = setup->left;
                    state->right = setup->right;
                    state->lowPoint = setup->lowPoint;
                    state->highPoint = setup->highPoint;
                    state->frame = 0;
                    state->canToss = 0;
                    state->catcher = setup->catcher;
                    animation_apply_frame(&thrower->actor, state->joints, state->clip, 0, NULL);
                    object_compute_radius(&thrower->actor);
                    return thrower;
                }
            }
            object_destroy(thrower);
        }
    }
    return NULL;
}
