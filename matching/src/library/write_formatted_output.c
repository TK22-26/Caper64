#include "common.h"
#include "sdk/format.h"

extern char gFormatSpaces[];
extern char gFormatZeros[];
extern char gFormatFlagChars[];
extern s32 gFormatFlagMasks[];
extern char gFormatQualifiers[];

#define WRITE_TEXT(text, length)                                \
    if ((length) > 0) {                                         \
        destination = write(destination, text, (length));       \
        if (!destination) {                                     \
            return field.count;                                 \
        }                                                       \
        field.count += (length);                                \
    }

#define WRITE_PADDING(text, length)                             \
    if ((length) > 0) {                                         \
        s32 left, chunk;                                        \
        for (left = (length); left > 0; left -= chunk) {        \
            chunk = (u32)left <= 32 ? left : 32;                \
            WRITE_TEXT(text, chunk);                            \
        }                                                       \
    }

s32 write_formatted_output(WriteText *write, char *destination, const char *format,
                           void *arguments)
{
    FormatField field;
    char buffer[32];
    const char *scan;
    char *flag;
    char type;

    field.count = 0;
    for (;;) {
        scan = format;
        for (type = *scan; *scan && *scan != '%'; type = *++scan) {
        }
        WRITE_TEXT(format, scan - format);
        if (!type) {
            break;
        }
        scan++;
        field.flags = 0;
        while ((flag = find_string_byte(gFormatFlagChars, *scan)) != NULL) {
            field.flags |= gFormatFlagMasks[flag - gFormatFlagChars];
            scan++;
        }
        if (*scan == '*') {
            field.width = FORMAT_ARG(arguments, s32);
            if (field.width < 0) {
                field.width = -field.width;
                field.flags |= FORMAT_LEFT;
            }
            scan++;
        } else {
            for (field.width = 0; (u8)(*scan - '0') < 10; scan++) {
                if (field.width < 999) {
                    field.width = field.width * 10 + *scan - '0';
                }
            }
        }
        if (*scan != '.') {
            field.precision = -1;
        } else {
            scan++;
            if (*scan == '*') {
                field.precision = FORMAT_ARG(arguments, s32);
                scan++;
            } else {
                for (field.precision = 0; (u8)(*scan - '0') < 10; scan++) {
                    if (field.precision < 999) {
                        field.precision = field.precision * 10 + *scan - '0';
                    }
                }
            }
        }
        field.qualifier = find_string_byte(gFormatQualifiers, *scan) ? *scan++ : 0;
        if (field.qualifier == 'l' && *scan == 'l') {
            field.qualifier = 'L';
            scan++;
        }

        format_output_field(&field, &arguments, *scan, buffer);
        field.width -= field.prefix + field.zeros + field.first + field.decimalZeros
                     + field.last + field.trailingZeros;
        if (!(field.flags & FORMAT_LEFT)) {
            WRITE_PADDING(gFormatSpaces, field.width);
        }
        WRITE_TEXT(buffer, field.prefix);
        WRITE_PADDING(gFormatZeros, field.zeros);
        WRITE_TEXT(field.digits, field.first);
        WRITE_PADDING(gFormatZeros, field.decimalZeros);
        WRITE_TEXT(field.digits + field.first, field.last);
        WRITE_PADDING(gFormatZeros, field.trailingZeros);
        if (field.flags & FORMAT_LEFT) {
            WRITE_PADDING(gFormatSpaces, field.width);
        }
        format = scan + 1;
    }
    return field.count;
}
