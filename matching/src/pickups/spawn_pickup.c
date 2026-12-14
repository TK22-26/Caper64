#include "room_models.h"
#include "game_strings.h"
#include "room_inventory.h"

RoomPickup *spawn_pickup(RoomSpawn *spawn)
{
    RoomModel *model;
    RoomPickup *pickup;

    if (!item_held(spawn->model)) {
        model = resource_load_models(gResourceCatalog, spawn->model);
        if (model) {
            pickup = object_create(gRoomActorList, 6, (RoomUpdate)check_pickup, NULL,
                                   NULL, NULL, sizeof(RoomPickup) - sizeof(RoomActor)
                                   + model->jointCount * sizeof(void *));
            if (pickup) {
                if (resource_populate_nodes(gResourceCatalog, &pickup->actor, model, pickup->joints, NULL)) {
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
