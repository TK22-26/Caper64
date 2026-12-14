#include "game_controller.h"
#include "room_motion.h"

void check_pickup(RoomPickup *pickup)
{
    RoomPoint delta, local;
    Basis matrix;

    if (pickup->actor.parent) {
        return;
    }
    delta.x = gPlayer->actor.position.x - pickup->actor.position.x;
    delta.y = gPlayer->actor.position.y - pickup->actor.position.y;
    delta.z = gPlayer->actor.position.z - pickup->actor.position.z;

    if (length_int3(&delta) < pickup->radius &&
        (gPad.buttons & 0x8000) && !(gPrevPad.buttons & 0x8000)) {
        local.x = 0;
        local.y = gPlayer->actor.angles.y;
        local.z = 0;
        euler_rotation_q12(&local, &matrix);
        local.x = pickup->actor.position.x - gPlayer->actor.position.x;
        local.y = 0;
        local.z = pickup->actor.position.z - gPlayer->actor.position.z;
        transform_transposed_q12(&matrix, &local, &local);
        if (local.z < 0) {
            player_start_pickup(gPlayer, &pickup->actor);
        }
    }
}
