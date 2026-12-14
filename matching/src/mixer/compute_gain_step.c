#include "common.h"
#include "sdk/mixer.h"

s16 compute_gain_step(f64 start, f64 target, s32 samples, u16 *fraction)
{
    f64 inverse, step, remainder;
    s16 whole, carry;

    if (samples == 0) {
        if (start <= target) {
            *fraction = 0xFFFF;
            return 0x7FFF;
        }
        *fraction = 0;
        return -0x8000;
    }

    inverse = 1.0 / samples;
    if (target < 1.0) {
        target = 1.0;
    }
    if (start <= 0.0) {
        start = 1.0;
    }

    /* The mixer applies one fixed-point step for every eight samples.
     * Bias before truncating to keep the fractional part positive. */
    step = (target - start) * inverse * 8.0;
    whole = step;
    remainder = step - whole + 1.0;
    carry = remainder;
    whole--;
    whole += carry;
    *fraction = (u32)((remainder - carry) * 65535.0);
    return whole;
}
