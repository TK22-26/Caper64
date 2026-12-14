#ifndef CAPER64_SDK_FORMAT_H
#define CAPER64_SDK_FORMAT_H

typedef char *WriteText(char *destination, const char *text, u32 size);

typedef struct {
    s32 quotient;
    s32 remainder;
} Division;

typedef struct {
    s64 quotient;
    s64 remainder;
} LongDivision;

typedef struct {
    union {
        s64 integer;
        f64 real;
        u16 words[4]; /* Big-endian: words[0] carries the sign of a double. */
    } value;
    char *digits;
    s32 prefix;
    s32 zeros;
    s32 first;
    s32 decimalZeros;
    s32 last;
    s32 trailingZeros;
    s32 precision;
    s32 width;
    u32 count;
    s32 flags;
    char qualifier;
} FormatField;

enum {
    FORMAT_SPACE = 1,
    FORMAT_PLUS = 2,
    FORMAT_LEFT = 4,
    FORMAT_ALT = 8,
    FORMAT_ZERO = 16
};

/* All variadic arguments here are 32-bit or 64-bit values in the o32 ABI. */
#define FORMAT_ARG(cursor, type)                                              \
    (*(type *)((u32)((cursor) = (void *)((((u32)(cursor) + sizeof(type) - 1) \
           & ~(sizeof(type) - 1)) + sizeof(type))) - sizeof(type)))

void *copy_bytes(void *dst, const void *src, u32 size);
u32 string_length(const char *text);
char *find_string_byte(char *text, s32 value);
Division divide_with_remainder(s32 dividend, s32 divisor);
LongDivision divide_long_pair(s64 dividend, s64 divisor);
s32 unpack_double(s16 *exponent, f64 *value);

void format_integer_digits(FormatField *field, char type);
void format_real_fields(FormatField *field, char type, char *digits, s16 count, s16 exponent);
void format_real_digits(FormatField *field, char type);
void format_output_field(FormatField *field, void **arguments, char type, char *buffer);
s32 write_formatted_output(WriteText *write, char *destination, const char *format,
                           void *arguments);
WriteText format_string_write;

#endif
