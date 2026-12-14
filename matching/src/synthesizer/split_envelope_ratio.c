#include "common.h"

f64 split_envelope_ratio(f64 value, s32 *exponent)
{
    f64 fraction;

    *exponent = 0;
    if (value == 0.0) {
        return value;
    }
    fraction = value > 0.0 ? value : -value;
    while (fraction >= 1.0) {
        fraction *= 0.5;
        (*exponent)++;
    }
    while (fraction < 0.5) {
        fraction *= 2.0;
        (*exponent)--;
    }
    return value > 0.0 ? fraction : -fraction;
}
