#include "common.h"
#include "sdk/format.h"
#include "game_strings.h"

void format_output_field(FormatField *field, void **arguments, char type, char *buffer)
{
    field->prefix = field->zeros = field->first = field->decimalZeros =
        field->last = field->trailingZeros = 0;

    switch (type) {
    case 'c':
        buffer[field->prefix++] = FORMAT_ARG(*arguments, s32);
        break;
    case 'd':
    case 'i':
        if (field->qualifier == 'l') {
            field->value.integer = FORMAT_ARG(*arguments, long);
        } else if (field->qualifier == 'L') {
            field->value.integer = FORMAT_ARG(*arguments, s64);
        } else {
            field->value.integer = FORMAT_ARG(*arguments, s32);
        }
        if (field->qualifier == 'h') {
            field->value.integer = (s16)field->value.integer;
        }
        if (field->value.integer < 0) {
            buffer[field->prefix++] = '-';
        } else if (field->flags & FORMAT_PLUS) {
            buffer[field->prefix++] = '+';
        } else if (field->flags & FORMAT_SPACE) {
            buffer[field->prefix++] = ' ';
        }
        field->digits = buffer + field->prefix;
        format_integer_digits(field, type);
        break;
    case 'X':
    case 'o':
    case 'u':
    case 'x':
        if (field->qualifier == 'l') {
            field->value.integer = FORMAT_ARG(*arguments, long);
        } else if (field->qualifier == 'L') {
            field->value.integer = FORMAT_ARG(*arguments, s64);
        } else {
            field->value.integer = FORMAT_ARG(*arguments, s32);
        }
        if (field->qualifier == 'h') {
            field->value.integer = (u16)field->value.integer;
        } else if (!field->qualifier) {
            field->value.integer = (u32)field->value.integer;
        }
        if (field->flags & FORMAT_ALT) {
            buffer[field->prefix++] = '0';
            if (type == 'x' || type == 'X') {
                buffer[field->prefix++] = type;
            }
        }
        field->digits = buffer + field->prefix;
        format_integer_digits(field, type);
        break;
    case 'E':
    case 'G':
    case 'e':
    case 'f':
    case 'g':
        field->value.real = FORMAT_ARG(*arguments, f64);
        if (field->value.words[0] & 0x8000) {
            buffer[field->prefix++] = '-';
        } else if (field->flags & FORMAT_PLUS) {
            buffer[field->prefix++] = '+';
        } else if (field->flags & FORMAT_SPACE) {
            buffer[field->prefix++] = ' ';
        }
        field->digits = buffer + field->prefix;
        format_real_digits(field, type);
        break;
    case 'n':
        if (field->qualifier == 'h') {
            *FORMAT_ARG(*arguments, s16 *) = field->count;
        } else if (field->qualifier == 'l') {
            *FORMAT_ARG(*arguments, long *) = field->count;
        } else if (field->qualifier == 'L') {
            *FORMAT_ARG(*arguments, s64 *) = field->count;
        } else {
            *FORMAT_ARG(*arguments, s32 *) = field->count;
        }
        break;
    case 'p':
        field->value.integer = (s32)FORMAT_ARG(*arguments, void *);
        field->digits = buffer + field->prefix;
        format_integer_digits(field, 'x');
        break;
    case 's':
        field->digits = FORMAT_ARG(*arguments, char *);
        field->first = string_length(field->digits);
        if (field->precision >= 0 && field->precision < field->first) {
            field->first = field->precision;
        }
        break;
    case '%':
        buffer[field->prefix++] = '%';
        break;
    default:
        buffer[field->prefix++] = type;
        break;
    }
}
