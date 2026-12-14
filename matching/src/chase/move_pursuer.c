#include "riders.h"
#include "room_motion.h"

void move_pursuer(Pursuer *pursuer, PursuitState *ride) {
    RoomPoint movement, adjusted;
    Triangle *next;

    movement = pursuer->actor.velocity;
    move_on_triangle_mesh(gRoomMesh, ride->floor, &next, &pursuer->actor.position,
                          &movement, &adjusted, 90, 0);
    pursuer->actor.velocity = movement;
    ride->floor = next;
    ride->cueBase = next->id;
    pursuer->actor.position.x += movement.x / 4096;
    pursuer->actor.position.y += movement.y / 4096;
    pursuer->actor.position.z += movement.z / 4096;
    pursuer->actor.transformsReady = 0;
}
