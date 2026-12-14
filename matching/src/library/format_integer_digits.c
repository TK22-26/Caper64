#include "common.h"
#include "sdk/format.h"

extern char gLowercaseDigits[];
extern char gUppercaseDigits[];

void format_integer_digits(FormatField *field, char type)
{
    char buffer[24];
    char *alphabet = gLowercaseDigits;
    s32 base;
    s32 i;
    u64 magnitude;
    LongDivision pair;

    if (type == 'X') {
        alphabet = gUppercaseDigits;
    }
    base = type == 'o' ? 8 : type != 'x' && type != 'X' ? 10 : 16;
    i = sizeof(buffer);
    magnitude = field->value.integer;
    if ((type == 'd' || type == 'i') && field->value.integer < 0) {
        magnitude = -magnitude;
    }

    /* The first unsigned division also handles the most negative signed value. */
    if (magnitude || field->precision != 0) {
        buffer[--i] = alphabet[magnitude % (u32)base];
    }
    field->value.integer = magnitude / (u32)base;
    while (field->value.integer > 0 && i > 0) {
        pair = divide_long_pair(field->value.integer, base);
        field->value.integer = pair.quotient;
        buffer[--i] = alphabet[pair.remainder];
    }
    field->first = sizeof(buffer) - i;
    copy_bytes(field->digits, &buffer[i], field->first);
    if (field->first < field->precision) {
        field->zeros = field->precision - field->first;
    }
    if (field->precision < 0 && (field->flags & (FORMAT_ZERO | FORMAT_LEFT)) == FORMAT_ZERO) {
        i = field->width - field->prefix - field->zeros - field->first;
        if (i > 0) {
            field->zeros += i;
        }
    }
}
