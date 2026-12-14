#include "common.h"
#include "sdk/format.h"

extern char gFormatZero[];

/* A number below one cannot have more leading zeros after the decimal
 * point than the requested precision. Keeping this as a statement macro
 * also preserves the register allocation of the original compiler. */
#define LIMIT_LEADING_ZEROS(power, precision) do { \
    if ((precision) < -(power)) {                  \
        (power) = -(precision);                    \
    }                                              \
} while (0)

void format_real_fields(FormatField *field, char type, char *digits, s16 count, s16 exponent)
{
    s32 used;

    if (count <= 0) {
        count = 1;
        digits = gFormatZero;
    }
    if (type == 'f' || ((type == 'g' || type == 'G') && exponent >= -4 &&
                        exponent < field->precision)) {
        /* Convert the exponent to the number of digits before the decimal point. */
        exponent++;
        if (type != 'f') {
            if (!(field->flags & FORMAT_ALT) && count < field->precision) {
                field->precision = count;
            }
            field->precision -= exponent;
            if (field->precision < 0) {
                field->precision = 0;
            }
        }
        if (exponent <= 0) {
            field->digits[field->first++] = '0';
            if (field->precision > 0 || (field->flags & FORMAT_ALT)) {
                field->digits[field->first++] = '.';
            }
            LIMIT_LEADING_ZEROS(exponent, field->precision);
            field->decimalZeros = -exponent;
            field->precision += exponent;
            if (field->precision < count) {
                count = field->precision;
            }
            copy_bytes(field->digits + field->first, digits, field->last = count);
            field->trailingZeros = field->precision - count;
        } else if (count < exponent) {
            copy_bytes(field->digits + field->first, digits, count);
            field->first += count;
            field->decimalZeros = exponent - count;
            if (field->precision > 0 || (field->flags & FORMAT_ALT)) {
                field->digits[field->first] = '.';
                field->last++;
            }
            field->trailingZeros = field->precision;
        } else {
            copy_bytes(field->digits + field->first, digits, exponent);
            count -= exponent;
            field->first += exponent;
            if (field->precision > 0 || (field->flags & FORMAT_ALT)) {
                field->digits[field->first++] = '.';
            }
            if (field->precision < count) {
                count = field->precision;
            }
            copy_bytes(field->digits + field->first, digits + exponent, count);
            field->first += count;
            field->decimalZeros = field->precision - count;
        }
    } else {
        /* Scientific notation keeps one digit before the decimal point. */
        if (type == 'g' || type == 'G') {
            if (count < field->precision) {
                field->precision = count;
            }
            if (--field->precision < 0) {
                field->precision = 0;
            }
            type = type == 'g' ? 'e' : 'E';
        }
        field->digits[field->first++] = *digits++;
        if (field->precision > 0 || (field->flags & FORMAT_ALT)) {
            field->digits[field->first++] = '.';
        }
        if (field->precision > 0) {
            count--;
            if (field->precision < count) {
                count = field->precision;
            }
            copy_bytes(field->digits + field->first, digits, count);
            field->first += count;
            field->decimalZeros = field->precision - count;
        }
        digits = field->digits + field->first;
        *digits++ = type;
        if (exponent >= 0) {
            *digits++ = '+';
        } else {
            *digits++ = '-';
            exponent = -exponent;
        }
        /* At least two exponent digits are required, including a leading zero. */
        if (exponent >= 100) {
            if (exponent >= 1000) {
                *digits++ = '0' + exponent / 1000;
                exponent %= 1000;
            }
            *digits++ = '0' + exponent / 100;
            exponent %= 100;
        }
        *digits++ = '0' + exponent / 10;
        *digits++ = '0' + exponent % 10;
        field->last = digits - (field->digits + field->first);
    }

    if ((field->flags & (FORMAT_ZERO | FORMAT_LEFT)) == FORMAT_ZERO) {
        used = field->prefix + field->first + field->decimalZeros + field->last
             + field->trailingZeros;
        if (used < field->width) {
            field->zeros = field->width - used;
        }
    }
}
