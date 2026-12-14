#include "common.h"
#include "sdk/format.h"
#include "game_strings.h"

s32 format_to_string(char *destination, const char *format, ...)
{
    void *arguments = __builtin_next_arg(format);
    s32 count = write_formatted_output(format_string_write, destination, format, arguments);

    if (count >= 0) {
        destination[count] = '\0';
    }
    return count;
}
