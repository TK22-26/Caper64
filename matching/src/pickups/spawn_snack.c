#include "room_models.h"

RoomActor *spawn_snack(RoomSpawn *spawn)
{
    RoomModel *model;
    RoomSnack *snack;

    if (pickup_available(spawn->id)) {
        model = resource_load_models(gResourceCatalog, spawn->model);
        if (model) {
            snack = object_create(gRoomActorList, 5, (RoomUpdate)pulse_snack, collect_snack,
                                   NULL, NULL, sizeof(RoomSnack) - sizeof(RoomActor)
                                   + model->jointCount * sizeof(void *));
            if (snack) {
                if (resource_populate_nodes(gResourceCatalog, &snack->actor, model, snack->joints, NULL)) {
                    snack->actor.position = spawn->position;
                    snack->actor.angles = spawn->angles;
                    snack->actor.scale = spawn->scale;
                    snack->pickup = spawn->id;
                    snack->actor.brightness = 0xBFF + 0x80 * random_below(8);
                    snack->step = 0x80;
                    object_compute_radius(&snack->actor);
                    return &snack->actor;
                }
                object_destroy(snack);
            }
        }
    }
    return NULL;
}
