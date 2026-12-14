#include "room_actors.h"
#include "sound_source.h"

s32 collect_snack(RoomActor *snack, RoomActor *other)
{
    RoomPoint first, second;

    switch (other->type) {
    case 4:
    case 17:
        if (contact_test_objects(other, snack, &first, &second)) {
            if (adjust_player_courage(1)) {
                play_sound_effect(snack, 0x88, 0, 4096);
                mark_pickup_collected(((RoomSnack *)snack)->pickup);
                object_destroy(snack);
            }
            return 1;
        }
    }
    return 0;
}
