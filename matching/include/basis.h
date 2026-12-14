#ifndef CAPER_BASIS_H
#define CAPER_BASIS_H

#include "common.h"

/* Fixed point matrices have four words per row, including the unused fourth axis. */
typedef struct {
    s32 x, y, z;
} Vector3;

typedef struct {
    s32 row[4][4];
} Basis;

void euler_rotation_q12(Vector3 *angles, Basis *dest);
void transpose_basis(Basis *matrix, Basis *dest);
void multiply_basis_q12(Basis *lhs, Basis *rhs, Basis *dest);
void transform_unscaled(Basis *matrix, Vector3 *src, Vector3 *dest);
void transform_q12(Basis *matrix, Vector3 *src, Vector3 *dest);
void transform_wide_q12(Basis *matrix, Vector3 *src, Vector3 *dest);

s32 distance_int3(Vector3 *a, Vector3 *b);
s16 heading_integer(s32 x1, s32 z1, s32 x2, s32 z2);
s16 heading_float(f32 x1, f32 z1, f32 x2, f32 z2);
u32 length_int3(Vector3 *point);
void square_components(Vector3 *vector, Vector3 *squares);
void transform_transposed_q12(Basis *matrix, Vector3 *src, Vector3 *dest);
void oriented_camera_pose_q12(Basis *output, Vector3 *eye, Vector3 *target, Vector3 *hint);

void pack_fixed_matrix(f32 matrix[4][4], void *dest);
s32 scale_by_fraction(s32 value, s32 numerator, s32 denominator);

#endif
