#include "basis.h"

extern s16 gArcSineTableQ12[];

s16 arcsine_q12(s16 value)
{
    if (value >= 0) {
        if (value > 4096) {
            value = 4096;
        }
        return gArcSineTableQ12[value];
    }
    value = -value;
    if (value > 4096) {
        value = 4096;
    }
    return -gArcSineTableQ12[value];
}
