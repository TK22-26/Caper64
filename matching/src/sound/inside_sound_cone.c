#include "sound_source.h"

s32 inside_sound_cone(SoundSource *source, SoundPosition *point) {
    if (sound_cone_half_plane(source->cone[0].x, source->cone[0].z, source->cone[1].x,
                              source->cone[1].z, point->x, point->z)) {
        if (sound_cone_half_plane(source->cone[1].x, source->cone[1].z, source->cone[2].x,
                                  source->cone[2].z, point->x, point->z)) {
            if (sound_cone_half_plane(source->cone[2].x, source->cone[2].z, source->cone[0].x,
                                      source->cone[0].z, point->x, point->z)) {
                return 1;
            }
        }
    }
    return 0;
}
