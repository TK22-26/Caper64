#include "common.h"
#include "sound_source.h"

s32 sound_cone_half_plane(f32 ax, f32 az, f32 bx, f32 bz, f32 x, f32 z) {
    return (z - az) * (bx - ax) - (x - ax) * (bz - az) <= 0.0;
}
