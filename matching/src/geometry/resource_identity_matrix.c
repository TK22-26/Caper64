#include "basis.h"
#include "scene_view.h"

void resource_identity_matrix(Basis *matrix)
{
    matrix->row[0][0] = 0x1000;
    matrix->row[1][1] = 0x1000;
    matrix->row[2][2] = 0x1000;
    matrix->row[0][1] = 0;
    matrix->row[0][2] = 0;
    matrix->row[0][3] = 0;
    matrix->row[1][0] = 0;
    matrix->row[1][2] = 0;
    matrix->row[1][3] = 0;
    matrix->row[2][0] = 0;
    matrix->row[2][1] = 0;
    matrix->row[2][3] = 0;
    matrix->row[3][0] = 0;
    matrix->row[3][1] = 0;
    matrix->row[3][2] = 0;
    matrix->row[3][3] = 0;
}
