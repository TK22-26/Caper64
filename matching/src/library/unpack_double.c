#include "common.h"

s32 unpack_double(s16 *exponent, f64 *value)
{
    u16 *words = (u16 *)value;
    s16 biased = (words[0] & 0x7FF0) >> 4;

    if (biased == 0x7FF) {
        *exponent = 0;
        if ((words[0] & 0xF) || words[1] || words[2] || words[3]) {
            return 2;
        }
        return 1;
    }
    if (biased > 0) {
        words[0] = (words[0] & 0x800F) | 0x3FF0;
        *exponent = biased - 1022;
        return -1;
    }
    /* Subnormal values take the original zero path. */
    if (biased < 0) {
        return 2;
    }
    *exponent = 0;
    return 0;
}
