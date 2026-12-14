#include "common.h"

f64 scale_double_by_power(f64 value, s32 power)
{
    if (power != 0) {
        value *= 1 << power;
    }
    return value;
}
