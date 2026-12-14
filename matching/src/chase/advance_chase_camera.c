#include "riders.h"

void advance_chase_camera(Rider *rider, RideState *ride) {
    if (advance_spline_cursor(&D_80095568)) {
        if (D_80095668 != NULL) {
            D_80095668->state.pursuit = 2;
        }
        if (ride->state != 3) {
            begin_chase_fade(rider, ride);
        }
        D_800B594C = 1;
    } else {
        aim_chase_camera(rider, ride);
    }
}
