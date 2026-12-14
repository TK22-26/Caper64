#include "riders.h"

s32 abs(s32 value);
void set_source_pitch(SoundSource *source, f32 pitch);
void animation_seek_frame(void **joints, RoomClip *clip, u32 frame);

static inline void advance_rider(RoomActor *actor, RideState *ride) {
    update_rider_motion((Rider *)actor, ride);
    accelerate_rider((Rider *)actor, ride);
    integrate_rider_velocity((Rider *)actor, ride);
    actor->transformValid = 0;
}

void tick_rider(RoomActor *actor) {
    RideState *ride = (RideState *)(actor + 1);
    s32 steer;

    if (!actor->suspended) {
        advance_chase_camera((Rider *)actor, ride);
        if (ride->sound) {
            if (D_80095560 == &D_80089C30) {
                steer = ride->steeringFrame - (s32)ride->steer->frameCount / 2;
                set_source_pitch(ride->sound, abs(steer));
            }
            update_sound_source((SoundActor *)actor, ride->sound);
        }
        if (ride->invulnerable) {
            --ride->invulnerable;
        }
        if (ride->pause) {
            --ride->pause;
        }
        switch ((u32)ride->state) {
            case 0:
                advance_rider(actor, ride);
                break;
            case 1:
                advance_rider(actor, ride);
                break;
            case 3:
                if (!D_800B2E44) {
                    D_800BB014 = 0;
                    object_resume_all();
                    object_destroy(actor);
                    if (D_80095668 != NULL) {
                        object_destroy(D_80095668);
                    }
                }
                break;
        }
        if (ride->current) {
            animation_apply_frame(actor, ride->joints, ride->current, ride->countdown, play_rider_cue);
            actor->transformValid = 0;
            if (++ride->countdown >= ride->current->frameCount) {
                ride->countdown = 0;
                if (ride->reacting) {
                    finish_rider_reaction((Rider *)actor, ride);
                }
            }
        }
        if (!ride->state && ride->steer) {
            animation_seek_frame(ride->joints, ride->steer, ride->steeringFrame);
        }
        update_listener_position(&actor->position);
    }
}
