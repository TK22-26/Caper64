#include "room_models.h"

s32 item_held(const char *name);
void check_pickup(RoomPickup *pickup);

RoomPickup *spawn_pickup(RoomSpawn *spawn)
{
    RoomModel *model;
    RoomPickup *pickup;

    if (!item_held(spawn->model)) {
        model = resource_load_models(D_800C0D88, spawn->model);
        if (model) {
            pickup = object_create(D_800BBB18, 6, (RoomUpdate)check_pickup, NULL,
                                   NULL, NULL, sizeof(RoomPickup) - sizeof(RoomActor)
                                   + model->jointCount * sizeof(void *));
            if (pickup) {
                if (resource_populate_nodes(D_800C0D88, &pickup->actor, model, pickup->joints, NULL)) {
                    copy_string(pickup->name, spawn->model);
                    pickup->radius = spawn->value;
                    pickup->actor.position = spawn->position;
                    pickup->actor.angles = spawn->angles;
                    pickup->actor.scale = spawn->scale;
                    pickup->id = spawn->id;
                    object_compute_radius(&pickup->actor);
                    return pickup;
                }
                object_destroy(pickup);
            }
        }
    }
    return NULL;
}
