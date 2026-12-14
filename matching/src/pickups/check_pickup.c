#include "game_controller.h"
#include "room_motion.h"

void player_start_pickup(RoomPlayer *player, RoomActor *item);

void check_pickup(RoomPickup *pickup)
{
    RoomPoint delta, local;
    Basis matrix;

    if (pickup->actor.suspended) {
        return;
    }
    delta.x = D_800BBA80->actor.position.x - pickup->actor.position.x;
    delta.y = D_800BBA80->actor.position.y - pickup->actor.position.y;
    delta.z = D_800BBA80->actor.position.z - pickup->actor.position.z;

    if (length_int3(&delta) < pickup->radius &&
        (D_800BFB50.buttons & 0x8000) && !(D_800BAFC0.buttons & 0x8000)) {
        local.x = 0;
        local.y = D_800BBA80->actor.angles.y;
        local.z = 0;
        euler_rotation_q12(&local, &matrix);
        local.x = pickup->actor.position.x - D_800BBA80->actor.position.x;
        local.y = 0;
        local.z = pickup->actor.position.z - D_800BBA80->actor.position.z;
        transform_transposed_q12(&matrix, &local, &local);
        if (local.z < 0) {
            player_start_pickup(D_800BBA80, &pickup->actor);
        }
    }
}
