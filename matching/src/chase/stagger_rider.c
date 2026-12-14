#include "riders.h"

s32 stagger_rider(Rider *rider, s32 obstacle) {
    RideState *ride = &rider->state;
    s32 staggered = 0;

    if (!ride->invulnerable) {
        ride->invulnerable = 90;
        ride->reacting = 1;
        ride->countdown = 0;
        if (obstacle) {
            ride->acceleration.x = ride->acceleration.y = ride->acceleration.z = 0;
            ride->current = ride->bump;
            play_sound_effect(rider, gChaseCourse->bump, 0, 4096);
            ride->pause = 6;
        } else {
            ride->pause = 6;
            rider->actor.velocity.x = rider->actor.velocity.y = rider->actor.velocity.z = 0;
            ride->acceleration.x = ride->acceleration.y = ride->acceleration.z = 0;
            ride->current = ride->fall;
            play_sound_effect(rider, gChaseCourse->fall, 0, 4096);
            play_sound_effect(rider, 0x80, 0, 4096);
        }
        ride->state = 1;
        if (!gCourageBoostActive && adjust_player_courage(-1) && gPlayerCourage <= 0) {
            gPlayerCourage = 0;
            gChaseFinished = 0;
            if (ride->state != 3) {
                begin_chase_fade(rider, ride);
            }
        }
        staggered = 1;
    }
    return staggered;
}
