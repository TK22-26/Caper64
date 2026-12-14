#include "props.h"

FallingProp *spawn_falling_prop(FallingSetup *setup) {
    RoomModel *model;
    FallingProp *prop;

    model = resource_load_models(D_800C0D88, setup->model);
    if (model != NULL) {
        prop = object_create(D_800BBB18, 10, tick_falling_prop, on_falling_prop_contact,
                             NULL, NULL, sizeof(RoomPoint) + model->jointCount * sizeof(RoomNode *));
        if (prop != NULL) {
            if (resource_populate_nodes(D_800C0D88, &prop->actor, model, (void **)prop->joints, NULL)) {
                prop->actor.velocity = setup->velocity;
                prop->actor.angles = setup->angles;
                prop->actor.position = setup->position;
                prop->acceleration.x = 0;
                prop->acceleration.y = 0;
                prop->acceleration.z = 0;
                object_compute_radius(&prop->actor);
                return prop;
            }
            object_destroy(prop);
        }
    }
    return NULL;
}
