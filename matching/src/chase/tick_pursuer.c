#include "riders.h"
#include "room_motion.h"

extern u32 D_80089E90[], D_80089E98;

RoomActor *visit_object_groups(RoomActor *actor, u32 *groups, u32 count,
                               RoomContact handler, u32 *flags);

void tick_pursuer(RoomActor *actor) {
    PursuitState *ride = (PursuitState *)(actor + 1);
    RoomPoint local, target, adjusted, movement;
    Float3 toward;
    Basis matrix;
    u32 contacts;
    Triangle *next;
    s32 heading, yaw, desired, delta;

    if (!actor->suspended) {
        if (ride->cooldown) {
            --ride->cooldown;
        }
        if (!ride->pursuit) {
            switch ((u32)ride->phase) {
                case 0:
                    if (!ride->delay--) {
                        if (ride->ramp) {
                            ride->speed = 0;
                            ride->phase = 1;
                            ride->acceleration = ride->goalSpeed / ride->ramp;
                        } else {
                            ride->phase = 2;
                        }
                    }
                    break;
                case 1:
                    if (!ride->ramp--) {
                        ride->phase = 2;
                        ride->speed = ride->goalSpeed;
                    } else {
                        ride->speed += ride->acceleration;
                    }
                    /* Fall through - update movement while accelerating. */
                case 2:
                    visit_object_groups(actor, D_80089E90, D_80089E98, pursuer_contact, &contacts);
                    move_pursuer((Pursuer *)actor, ride);
                    if (distance_int3(&D_800BBAB4->position, &actor->position) > 1300) {
                        ride->speed = 46 << 12;
                    } else {
                        ride->speed = 31 << 12;
                    }
                    if (!ride->turnTimer--) {
                        RoomActor *player;
                        RoomPoint *origin;
                        ride->turnTimer = ride->turnInterval;
                        /* Keep the target lookup separate from copying its position. */
                        do {
                            player = D_800BBAB4;
                        } while (0);
                        origin = &actor->position;
                        target = player->position;
                        if (find_actor_detour(ride->floor, origin, &target)) {
                            heading = -heading_integer(-actor->position.z, actor->position.x,
                                                       -target.z, target.x);
                        } else {
                            toward.x = target.x - actor->position.x;
                            toward.y = target.y - actor->position.y;
                            toward.z = target.z - actor->position.z;
                            normalize_float3(&toward, &toward);
                            movement.x = toward.x * ride->speed;
                            movement.y = 0;
                            movement.z = toward.z * ride->speed;
                            move_on_triangle_mesh(D_800B2F70, ride->floor, &next, origin,
                                                  &movement, &adjusted, 90, 1220);
                            adjusted.x = actor->position.x + adjusted.x / 4096;
                            adjusted.z = actor->position.z + adjusted.z / 4096;
                            heading = -heading_integer(-actor->position.z, actor->position.x,
                                                       -adjusted.z, adjusted.x);
                        }
                        desired = heading & 0xFFF;
                        yaw = actor->angles.y & 0xFFF;
                        delta = desired - yaw;
                        heading = delta & 0xFFF;
                        ride->yaw = yaw << 12;
                        ride->turnsLeft = ride->turnFrames;
                        if (heading >= 2048) {
                            ride->turnStep = -(((4096 - heading) << 12) / ride->turnFrames);
                        } else {
                            ride->turnStep = (heading << 12) / ride->turnFrames;
                        }
                    }
                    if (ride->turnsLeft--) {
                        ride->yaw += ride->turnStep;
                        actor->angles.y = ride->yaw / 4096;
                    }
                    local.y = actor->angles.y;
                    local.x = 0;
                    local.z = 0;
                    euler_rotation_q12(&local, &matrix);
                    local.x = 0;
                    local.y = 0;
                    local.z = -ride->speed;
                    transform_wide_q12(&matrix, &local, &actor->velocity);
                    break;
            }
        }

        if (ride->current) {
            animation_apply_frame(actor, ride->joints, ride->current, ride->frame, play_pursuer_cue);
            actor->transformValid = 0;
            if (++ride->frame >= ride->current->frameCount) {
                ride->frame = 0;
                if (ride->reacting) {
                    ride->current = NULL;
                    resume_pursuer((Pursuer *)actor, ride);
                }
            }
        }
    }
}
