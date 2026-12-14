#include "common.h"
#include "sdk/format.h"

char *format_string_write(char *dst, const char *text, u32 size)
{
    copy_bytes(dst, text, size);
    return dst + size;
}
