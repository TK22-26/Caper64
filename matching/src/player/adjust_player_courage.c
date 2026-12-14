#include "room_actors.h"

s32 adjust_player_courage(s32 delta)
{
    s32 changed = 0;

    if (delta > 0 && D_800BAFF4 < 7) {
        changed = 1;
        D_800BAFF4 += delta;
    }
    if (delta < 0 && D_800BAFF4 > 0) {
        changed = 1;
        D_800BAFF4 += delta;
    }
    if (D_800BAFF4 > 7) {
        D_800BAFF4 = 7;
    }
    if (D_800BAFF4 < 0) {
        D_800BAFF4 = 0;
    }
    return changed;
}
