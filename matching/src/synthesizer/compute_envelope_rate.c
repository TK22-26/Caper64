#include "common.h"

typedef struct {
    f64 values[8];
} LogTable;

extern const LogTable gEnvelopeLogTable;

static __inline__ f64 normalize_ratio(f64 value, s32 *exponent)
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

s16 compute_envelope_rate(f64 start, f64 target, s32 samples, u16 *fraction)
{
    f64 reciprocal = 1.0 / samples;
    f64 ratio;
    f64 factor;
    f64 result;
    s32 power;
    s32 exponent;
    s16 whole;
    LogTable logs;

    if (samples == 0) {
        if (start <= target) {
            *fraction = 0xFFFF;
            return 0x7FFF;
        }
        *fraction = 0;
        return 0;
    }
    if (target < 1.0) {
        target = 1.0;
    }
    if (start <= 0.0) {
        start = 1.0;
    }

    /* Approximate the per-sample multiplier, then advance by eight samples. */
    logs = gEnvelopeLogTable;
    power = (s32)(reciprocal * 1073741824.0);
    ratio = normalize_ratio(target / start, &exponent);
    factor = (logs.values[(s32)(ratio * 16.0) - 8] + exponent) * 0.6931471805599453
        / 1073741824.0 + 1.0;
    result = 1.0;
    while (power) {
        if (power & 1) {
            result *= factor;
        }
        power >>= 1;
        factor *= factor;
    }
    result *= result;
    result *= result;
    result *= result;
    whole = (s32)result;
    *fraction = (s32)((result - (f32)whole) * 65535.0);
    return whole;
}
