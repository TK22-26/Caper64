#include "sound_source.h"
#include "trig_table.h"

extern void euler_rotation_q12(SoundPosition *rotation, s32 *matrix);
extern void transform_q12(s32 *matrix, SoundPosition *from, SoundPosition *to);

void build_sound_cone(SoundSource *source, SoundPosition *origin, s32 angle, s32 spread) {
    SoundPosition rotation, left, right;
    s32 basis[18];
    s32 tangent;
    s32 index = (spread & 0xFFE) >> 1;

    tangent = (D_80089EE0[index].sine * 4096) / D_80089EE0[index].cosine;
    left.y = 0;
    right.y = 0;
    rotation.x = 0;
    rotation.y = angle;
    rotation.z = 0;
    left.z = -8192;
    right.z = -8192;
    left.x = (s32)((u32)tangent << 13) >> 12;
    right.x = -left.x;

    euler_rotation_q12(&rotation, basis);
    transform_q12(basis, &left, &left);
    transform_q12(basis, &right, &right);

    source->cone[0].x = origin->x;
    source->cone[0].z = origin->z;
    source->cone[1].x = left.x + origin->x;
    source->cone[1].z = left.z + origin->z;
    source->cone[2].x = right.x + origin->x;
    source->cone[2].z = right.z + origin->z;
}
