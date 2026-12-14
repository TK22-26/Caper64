#include "common.h"

/* Coefficients for the odd sine polynomial, followed by 1/pi and a split pi. */
static const f64 coefficients[4] = {
    -0.16666659550427756, 0.008333066246082155,
    -0.0001980960290193795, 2.605780637968037e-06
};
const f64 inversePi = 0.3183098861837907;
const f64 piHigh = 3.1415926218032837;
const f64 piLow = 3.178650954705639e-08;
const f32 largeAngleResult = 0.0f;

/* The shared exceptional return value has its own location in read-only data. */
const union { u32 bits; f32 value; } sineNaN
    __attribute__((section(".rdata"))) = { 0x7F810000u };

#define SINE_CORRECTION(z)                                             \
    (((coefficients[3] * (z) + coefficients[2]) * (z) + coefficients[1]) \
        * (z) + coefficients[0])

f32 sine_single(f32 value)
{
    s32 turns;
    f64 x;
    f64 scaled;
    f64 result;
    f64 square;
    f64 factor;
    s32 magnitude = *(s32 *)&value >> 22;

    /* Compare the exponent and the first fraction bit, ignoring the sign. */
    magnitude &= 0x1FF;

    if (magnitude < 255) {
        x = value;
        if (magnitude >= 230) {
            square = x * x;
            factor = SINE_CORRECTION(square);
            result = x + x * square * factor;
            return result;
        }
        return value;
    }
    if (magnitude < 310) {
        x = value;
        /* Subtract an integer multiple of pi before evaluating the polynomial. */
        scaled = x * inversePi;
        turns = scaled >= 0 ? (s32)(scaled + 0.5) : (s32)(scaled - 0.5);
        scaled = turns;
        x -= scaled * piHigh;
        x -= scaled * piLow;
        square = x * x;
        factor = SINE_CORRECTION(square);
        result = x + x * square * factor;
        if (!(turns & 1)) {
            return result;
        }
        return -(f32)result;
    }
    if (value != value) {
        return sineNaN.value;
    }
    return largeAngleResult;
}
