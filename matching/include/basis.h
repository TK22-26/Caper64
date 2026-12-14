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

void transpose_basis(Basis *matrix, Basis *dest);
void multiply_basis_q12(Basis *lhs, Basis *rhs, Basis *dest);
void transform_unscaled(Basis *matrix, Vector3 *src, Vector3 *dest);
void transform_q12(Basis *matrix, Vector3 *src, Vector3 *dest);
void transform_wide_q12(Basis *matrix, Vector3 *src, Vector3 *dest);

#endif
