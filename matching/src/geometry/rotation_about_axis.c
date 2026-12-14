#include "common.h"
#include "contact.h"

void rotation_about_axis(Vector3 *axis, s16 angle, Basis *dest)
{
    Vector3 angles, projected;
    Basis align;
    s16 roll;

    angles.x = 0;
    angles.y = 0;
    roll = -heading_integer(0, 0, axis->x, axis->y);
    angles.z = roll;
    euler_rotation_q12(&angles, &align);
    transform_wide_q12(&align, axis, &projected);
    angles.y = -heading_integer(0, 0, projected.z, projected.x);
    angles.z = roll;
    angles.x = 0;
    euler_rotation_q12(&angles, &align);
    angles.y = 0;
    angles.z = angle;
    angles.x = 0;
    euler_rotation_q12(&angles, dest);
    multiply_transposed_basis(&align, dest, dest);
    multiply_basis_q12(dest, &align, dest);
}
