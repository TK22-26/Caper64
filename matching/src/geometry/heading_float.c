#include "common.h"
#include "contact.h"

s16 heading_float(f32 x1, f32 z1, f32 x2, f32 z2)
{
    f32 dz = z2 - z1;
    f32 dx = x2 - x1;
    f32 zz, xx, length;
    s16 angle;

    zz = dz * dz;
    xx = dx * dx;
    length = sqrtf(zz + xx);
    angle = 0;
    if (length > 0.001f) {
        if (xx < zz) {
            angle = arcsine_q12(dx / length * 4096.0f);
            if (z2 > z1) {
                angle = 1024 - angle;
            } else {
                angle -= 1024;
            }
        } else {
            angle = arcsine_q12(dz / length * 4096.0f);
            if (x1 > x2) {
                if (z2 < z1) {
                    angle = -2048 - angle;
                } else {
                    angle = 2048 - angle;
                }
            }
        }
    }
    return angle;
}
