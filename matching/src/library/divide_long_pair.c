#include "common.h"
#include "sdk/format.h"

LongDivision divide_long_pair(s64 dividend, s64 divisor)
{
    LongDivision result;

    result.quotient = dividend / divisor;
    result.remainder = dividend - divisor * result.quotient;
    if (result.quotient < 0 && result.remainder > 0) {
        result.quotient++;
        result.remainder -= divisor;
    }
    return result;
}
