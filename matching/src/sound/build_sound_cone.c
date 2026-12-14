#include "sound_source.h"
#include "trig_table.h"

void build_sound_cone(SoundSource *source, SoundPosition *origin, s32 angle, s32 spread) {
    SoundPosition rotation, left, right;
    /* The retail stack frame leaves eight bytes between the matrix and saved registers. */
    struct {
        Basis basis;
        u32 reserved[2];
    } rotationMatrix;
    s32 tangent;
    s32 index = (spread & 0xFFE) >> 1;

    tangent = (gSinCosTableQ12[index].sine * 4096) / gSinCosTableQ12[index].cosine;
    left.y = 0;
    right.y = 0;
    rotation.x = 0;
    rotation.y = angle;
    rotation.z = 0;
    left.z = -8192;
    right.z = -8192;
    left.x = (s32)((u32)tangent << 13) >> 12;
    right.x = -left.x;

    euler_rotation_q12(&rotation, &rotationMatrix.basis);
    transform_q12(&rotationMatrix.basis, &left, &left);
    transform_q12(&rotationMatrix.basis, &right, &right);

    source->cone[0].x = origin->x;
    source->cone[0].z = origin->z;
    source->cone[1].x = left.x + origin->x;
    source->cone[1].z = left.z + origin->z;
    source->cone[2].x = right.x + origin->x;
    source->cone[2].z = right.z + origin->z;
}
