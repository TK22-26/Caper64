#include "basis.h"

void transform_transposed_unscaled(Basis *matrix, Vector3 *src, Vector3 *dest)
{
    Basis transposed;

    transpose_basis(matrix, &transposed);
    transform_unscaled(&transposed, src, dest);
}
