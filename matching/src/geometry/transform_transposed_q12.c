#include "basis.h"

void transform_transposed_q12(Basis *matrix, Vector3 *src, Vector3 *dest)
{
    Basis transposed;

    transpose_basis(matrix, &transposed);
    transform_q12(&transposed, src, dest);
}
