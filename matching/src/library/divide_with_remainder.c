#include "common.h"
#include "sdk/format.h"

Division divide_with_remainder(s32 dividend, s32 divisor)
{
    Division result;

    result.quotient = dividend / divisor;
    result.remainder = dividend - divisor * result.quotient;
    if (result.quotient < 0 && result.remainder > 0) {
        result.quotient++;
        result.remainder -= divisor;
    }
    return result;
}
