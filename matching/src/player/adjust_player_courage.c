#include "room_actors.h"

s32 adjust_player_courage(s32 delta)
{
    s32 changed = 0;

    if (delta > 0 && gPlayerCourage < 7) {
        changed = 1;
        gPlayerCourage += delta;
    }
    if (delta < 0 && gPlayerCourage > 0) {
        changed = 1;
        gPlayerCourage += delta;
    }
    if (gPlayerCourage > 7) {
        gPlayerCourage = 7;
    }
    if (gPlayerCourage < 0) {
        gPlayerCourage = 0;
    }
    return changed;
}
