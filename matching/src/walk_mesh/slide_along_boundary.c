#include "geometry.h"

void slide_along_boundary(Float3 *from, Float3 *to, Float3 *hit, Float3 *normal,
                          Float3 *movement, Float3 *velocity, f32 restitution, s32 iteration)
{
    Float3 remaining, contact;
    f32 into, x, z, vx, vz;

    contact.x = hit->x + normal->x;
    contact.z = hit->z + normal->z;
    remaining.x = to->x - contact.x;
    remaining.z = to->z - contact.z;
    contact.x -= from->x;
    contact.z -= from->z;

    /* After four passes, stop at contact instead of sliding into another edge. */
    if (iteration < 4) {
        into = normal->x * remaining.x + normal->z * remaining.z;
        x = normal->x * into;
        z = normal->z * into;
        movement->x = contact.x + (remaining.x - x);
        movement->z = contact.z + (remaining.z - z);
    } else {
        movement->x = contact.x;
        movement->z = contact.z;
    }
    if (movement->x < 0) {
        movement->x -= 0.5f;
    } else {
        movement->x += 0.5f;
    }
    if (movement->z < 0) {
        movement->z -= 0.5f;
    } else {
        movement->z += 0.5f;
    }
    movement->x = (s32)movement->x;
    movement->z = (s32)movement->z;
    remaining.x = velocity->x;
    remaining.z = velocity->z;
    into = normal->x * remaining.x + normal->z * remaining.z;
    x = normal->x * into;
    z = normal->z * into;
    vx = remaining.x - x;
    vz = remaining.z - z;
    x *= restitution;
    z *= restitution;
    velocity->x = vx - x;
    velocity->z = vz - z;
}
