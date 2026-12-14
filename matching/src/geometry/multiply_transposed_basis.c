#include "basis.h"

void multiply_transposed_basis(Basis *matrix, Basis *src, Basis *dest)
{
    Basis transposed;

    transpose_basis(matrix, &transposed);
    multiply_basis_q12(&transposed, src, dest);
}
