#include "riders.h"
#include "room_motion.h"

extern u32 D_80089E80[], D_80089E8C;

s32 abs(s32 value);

RoomActor *visit_object_groups(RoomActor *actor, u32 *groups, u32 count,
                               RoomContact handler, u32 *flags);

static inline void steer_rider(Rider *rider, RideState *ride, s32 turn) {
    rider->actor.angles.y += turn;
    if (rider->actor.angles.y > ride->pathYaw + 1152) {
        rider->actor.angles.y = ride->pathYaw + 1152;
    }
    if (rider->actor.angles.y < ride->pathYaw - 1152) {
        rider->actor.angles.y = ride->pathYaw - 1152;
    }
}

void update_rider_motion(Rider *rider, RideState *ride) {
    RoomPoint movement, angles, local;
    Float3 point;
    Basis inverse;
    u32 contacts = 0;
    Triangle *next;
    s32 displacement;
    f32 speed;

    visit_object_groups(&rider->actor, D_80089E80, D_80089E8C, rider_contact, &contacts);
    movement = rider->actor.velocity;
    move_on_triangle_mesh(D_800B2F70, ride->floor, &next, &rider->actor.position,
                          &movement, &rider->actor.velocity, 70, 4096);
    ride->floor = next;
    ride->cueBase = next->id;
    rider->actor.position.y = plane_height(ride->floor, &rider->actor.position);
    rider->actor.position.x += movement.x / 4096;
    rider->actor.position.z += movement.z / 4096;
    ride->lastYaw = rider->actor.angles.y;

    if (D_800BFB50.buttons & 0x300) {
        if (D_800BFB50.buttons & 0x100) {
            steer_rider(rider, ride, 40);
            ride->root->angles.z = -60;
            if (ride->steer) {
                ride->steeringFrame = 0;
            }
        }
        if (D_800BFB50.buttons & 0x200) {
            steer_rider(rider, ride, -40);
            ride->root->angles.z = 60;
            if (ride->steer) {
                ride->steeringFrame = ride->steer->frameCount - 1;
            }
        }
    } else {
        s32 stick = D_800BFB50.x;
        if (abs(stick) > 8) {
            steer_rider(rider, ride, stick * 1780 / 4096);
        }
        if (ride->steer) {
            ride->steeringFrame = D_800BFB50.x * ((ride->steer->frameCount << 8) / 160);
            ride->steeringFrame = ride->steeringFrame / 256 + ride->steer->frameCount / 2;
            if (ride->steeringFrame < 0) {
                ride->steeringFrame = 0;
            }
            if ((u32)ride->steeringFrame >= ride->steer->frameCount) {
                ride->steeringFrame = ride->steer->frameCount - 1;
            }
        }
        ride->root->angles.z = -D_800BFB50.x;
    }

    spline_position_and_angles(&D_80095598, &point, &angles);
    local.x = 0;
    local.z = 0;
    local.y = angles.y;
    euler_rotation_q12(&local, &inverse);
    transpose_basis(&inverse, &inverse);
    local.x = point.x;
    local.z = point.z;
    local.y = 0;
    local.x = rider->actor.position.x - local.x;
    local.z = rider->actor.position.z - local.z;
    local.y = 0;
    transform_wide_q12(&inverse, &local, &local);

    displacement = local.z;
    if (displacement < 0) {
        displacement = -displacement;
    }
    if (displacement < 30) {
        ride->pathYaw = (angles.y & 0xFFF) + 4096;
    }
    speed = (s32)(f32)(-local.z * 2) + D_80095598.speed;
    if (speed > 0.0f) {
        set_spline_speed(&D_80095598, speed);
    } else {
        set_spline_speed(&D_80095598, 0.0f);
    }
    advance_spline_cursor(&D_80095598);
}
