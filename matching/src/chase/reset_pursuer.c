#include "riders.h"

extern RoomActor *D_800BBA70[];

/* The chase rider heads actor group 17, also addressed directly as D_800BBAB4. */
#define CHASE_RIDER (D_800BBA70[17])

void reset_pursuer(Pursuer *pursuer, PursuitState *ride, s32 mode) {
    RoomPoint angles, target;
    Basis matrix;
    s32 heading, yaw, desired;

    ride->frame = 0;
    ride->reacting = 0;
    ride->turnInterval = 6;
    ride->turnFrames = 6;
    ride->speed = 31 << 12;
    ride->goalSpeed = 31 << 12;
    ride->current = ride->run;

    angles.x = 0;
    angles.y = CHASE_RIDER->angles.y;
    angles.z = 0;
    euler_rotation_q12(&angles, &matrix);

    /* Both cartridges transform the stack vector at sp+0x20 without first filling it. */
    transform_q12(&matrix, &target, &target);
    target.x += CHASE_RIDER->position.x;
    target.y += CHASE_RIDER->position.y;
    target.z += CHASE_RIDER->position.z;

    heading = -heading_integer(-pursuer->actor.position.z, pursuer->actor.position.x,
                               -target.z, target.x);
    desired = heading & 0xFFF;
    yaw = pursuer->actor.angles.y & 0xFFF;
    heading = (desired - yaw) & 0xFFF;
    ride->yaw = yaw << 12;
    ride->turnsLeft = ride->turnFrames;
    if (heading >= 2048) {
        ride->turnStep = -(((4096 - heading) << 12) / ride->turnFrames);
    } else {
        ride->turnStep = (heading << 12) / ride->turnFrames;
    }

    ride->pursuit = 0;
    ride->phase = 2;
    ride->delay = 0;
    ride->ramp = 5;
    ride->turnTimer = ride->turnInterval;
    if (mode) {
        ride->delay = 0;
        ride->ramp = 20;
    }
    if (ride->delay) {
        ride->phase = 0;
    } else if (ride->ramp) {
        ride->speed = 0;
        ride->phase = 1;
        ride->acceleration = ride->goalSpeed / ride->ramp;
    } else {
        ride->phase = 2;
    }
}
