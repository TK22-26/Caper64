#include "common.h"
#include "contact.h"

s16 heading_integer(s32 x1, s32 z1, s32 x2, s32 z2)
{
    s32 dz = z2 - z1;
    s32 dx = x2 - x1;
    s32 zz, xx, length;
    s16 angle;

    /* Preserve the slope while bringing both deltas into signed halfwords. */
    while (dz > 32767 || dz < -32768) {
        dz >>= 1;
        dx >>= 1;
    }
    while (dx > 32767 || dx < -32768) {
        dx >>= 1;
        dz >>= 1;
    }
    zz = dz * dz;
    xx = dx * dx;
    length = sqrtf((f32)zz + (f32)xx);
    angle = 0;
    if (length) {
        if (xx < zz) {
            angle = arcsine_q12((dx << 12) / length);
            if (z2 > z1) {
                angle = 1024 - angle;
            } else {
                angle -= 1024;
            }
        } else {
            angle = arcsine_q12((dz << 12) / length);
            if (x2 < x1) {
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
