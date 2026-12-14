#include "common.h"
#include "sdk/format.h"

/* 10^(2^i), then the three-byte NaN and infinity labels. */
extern const f64 gDecimalPowers[9];
extern const char gFormatNaN[];
extern const char gFormatInfinity[];

void format_real_digits(FormatField *field, char type)
{
    char buffer[32];
    char *digits = buffer;
    f64 value = field->value.real;
    s16 exponent;
    s16 count;
    s16 category;
    s32 remaining;
    s32 i;

    if (field->precision < 0) {
        field->precision = 6;
    } else if (field->precision == 0 && (type == 'g' || type == 'G')) {
        field->precision = 1;
    }
    category = unpack_double(&exponent, &field->value.real);
    if (category > 0) {
        char *out = field->digits;
        const char *special = category == 2 ? gFormatNaN : gFormatInfinity;

        field->first = 3;
        __builtin_memcpy(out, special, 3);
        return;
    }
    if (category == 0) {
        count = 0;
        exponent = 0;
    } else {
        s32 power;
        s32 scale;

        if (value < 0.0) {
            value = -value;
        }
        /* Estimate the decimal exponent and scale by powers of 10^4. */
        exponent = exponent * 30103 / 100000 - 4;
        if (exponent < 0) {
            scale = (-exponent + 3) & ~3;
            exponent = -scale;
            for (power = 0; scale > 0; scale >>= 1, power++) {
                if (scale & 1) {
                    value *= gDecimalPowers[power];
                }
            }
        } else if (exponent > 0) {
            f64 divisor = 1.0;

            exponent &= ~3;
            scale = exponent;
            for (power = 0; scale > 0; scale >>= 1, power++) {
                if (scale & 1) {
                    divisor *= gDecimalPowers[power];
                }
            }
            value /= divisor;
        }

        remaining = field->precision + 6;
        if (type == 'f') {
            remaining += 4 + exponent;
        }
        if (remaining > 19) {
            remaining = 19;
        }
        /* Leave one extra leading digit for a carry during rounding. */
        *digits++ = '0';
        while (remaining > 0 && value > 0.0) {
            s32 chunk = value;
            Division pair;

            remaining -= 8;
            digits += 8;
            if (remaining > 0) {
                value = (value - chunk) * 1.0e8;
            }
            i = 8;
            while (chunk > 0 && --i >= 0) {
                pair = divide_with_remainder(chunk, 10);
                *--digits = '0' + pair.remainder;
                chunk = pair.quotient;
            }
            while (--i >= 0) {
                *--digits = '0';
            }
            digits += 8;
        }
        {
            char *last = digits - 1;

            remaining = last - buffer;
        }
        exponent += 7;
        digits = buffer + 1;
        while (*digits == '0') {
            digits++;
            exponent--;
            remaining--;
        }
        count = field->precision + (type == 'f' ? 1 + exponent : type == 'e' || type == 'E');
        if (remaining < count) {
            count = remaining;
        }
        if (count > 0) {
            char trailing = count < remaining && digits[count] >= '5' ? '9' : '0';
            s32 trim = count - 1;

            while (digits[trim] == trailing) {
                count--;
                trim--;
            }
            if (trailing == '9') {
                digits[trim]++;
            }
            if (trim < 0) {
                digits--;
                count++;
                exponent++;
            }
        }
    }
    format_real_fields(field, type, digits, count, exponent);
}
