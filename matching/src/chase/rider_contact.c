#include "riders.h"
#include "room_motion.h"

s32 rider_contact(RoomActor *actor, RoomActor *other) {
    RoomPoint point, hit, stationary;
    Rider *rider = (Rider *)actor;

    switch ((u32)other->type) {
        case 16:
            if (other->contact != NULL) {
                return other->contact(other, actor);
            }
            break;
        case 2:
            if (contact_test_objects(other, actor, &point, &hit)) {
                if (!rider->state.invulnerable) {
                    stationary.x = stationary.y = stationary.z = 0;
                    if (contact_resolve_ground_motion(&hit, &actor->velocity, &point,
                                                      &stationary, 0xFFFF)) {
                        stagger_rider(rider, 1);
                    }
                }
                return 1;
            }
            break;
        case 5:
            if (contact_test_objects(other, actor, &point, &hit)) {
                if (adjust_player_courage(1)) {
                    play_sound_effect(actor, 0x88, 0, 4096);
                    object_destroy(other);
                }
                return 1;
            }
            break;
    }
    return 0;
}
