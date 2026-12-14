#include "room_models.h"
#include "props.h"

RoomActor *create_room_prop(RoomSpawn *spawn)
{
    RoomModel *model = resource_load_models(gResourceCatalog, spawn->model);
    RoomClip *clip;
    RoomProp *prop;

    if (!model) {
        return NULL;
    }
    clip = resource_load_commands(gResourceCatalog, spawn->clip);
    prop = object_create(gRoomProps, !spawn->kind ? 1 : 2,
                         clip ? (RoomUpdate)animate_room_prop : NULL,
                         spawn->kind ? handle_prop_contact : NULL, NULL, NULL,
                         sizeof(RoomPropState) + model->jointCount * sizeof(void *));
    if (prop) {
        RoomPropState *state = &prop->state;
        if (resource_populate_nodes(gResourceCatalog, &prop->actor, model, state->joints, NULL)) {
            prop->actor.position = spawn->position;
            prop->actor.angles = spawn->angles;
            prop->actor.scale = spawn->scale;
            prop->actor.velocity.x = 0;
            prop->actor.velocity.y = 0;
            prop->actor.velocity.z = 0;
            state->frame = spawn->value;
            state->clip = clip;
            if (clip) {
                animation_seek_frame(state->joints, clip, state->frame);
            }
            object_compute_radius(&prop->actor);
            return &prop->actor;
        }
        object_destroy(prop);
    }
    return NULL;
}
