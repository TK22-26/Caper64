#include "basis.h"

extern s16 D_8008DEE0[];

s16 arcsine_q12(s16 value)
{
    if (value >= 0) {
        if (value > 4096) {
            value = 4096;
        }
        return D_8008DEE0[value];
    }
    value = -value;
    if (value > 4096) {
        value = 4096;
    }
    return -D_8008DEE0[value];
}
