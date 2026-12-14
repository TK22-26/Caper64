#include "room_models.h"

void pulse_snack(RoomSnack *snack);
s32 collect_snack(RoomActor *snack, RoomActor *other);
u32 random_below(u32 limit);

RoomSnack *spawn_snack(RoomSpawn *spawn)
{
    RoomModel *model;
    RoomSnack *snack;

    if (pickup_available(spawn->id)) {
        model = resource_load_models(D_800C0D88, spawn->model);
        if (model) {
            snack = object_create(D_800BBB18, 5, (RoomUpdate)pulse_snack, collect_snack,
                                   NULL, NULL, sizeof(RoomSnack) - sizeof(RoomActor)
                                   + model->jointCount * sizeof(void *));
            if (snack) {
                if (resource_populate_nodes(D_800C0D88, &snack->actor, model, snack->joints, NULL)) {
                    snack->actor.position = spawn->position;
                    snack->actor.angles = spawn->angles;
                    snack->actor.scale = spawn->scale;
                    snack->pickup = spawn->id;
                    snack->actor.brightness = 0xBFF + 0x80 * random_below(8);
                    snack->step = 0x80;
                    object_compute_radius(&snack->actor);
                    return snack;
                }
                object_destroy(snack);
            }
        }
    }
    return NULL;
}
