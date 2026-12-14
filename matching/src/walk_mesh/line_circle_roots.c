#include "geometry.h"

s32 line_circle_roots(Float3 *from, Float3 *to, Float3 *center, f32 radius, f32 *first, f32 *second)
{
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    f32 a, b, c, discriminant;
    f64 x = from->x, z = from->z, cx = center->x, cz = center->z;

    a = dx * dx + dz * dz;
    b = 2 * (dx * (from->x - center->x) + dz * (from->z - center->z));
    c = cx * cx + cz * cz + x * x + z * z - 2 * (cx * x + cz * z) - (f64)radius * radius;
    discriminant = b * b - 4 * a * c;
    if (discriminant >= 0) {
        if (discriminant == 0) {
            if (a != 0) {
                *first = -b / (2 * a);
                *second = 0;
                return 1;
            }
        } else if (a != 0) {
            *first = (-b - sqrtf(discriminant)) / (2 * a);
            *second = (-b + sqrtf(discriminant)) / (2 * a);
            return 2;
        }
    }
    return 0;
}
