#include "common.h"

u32 string_length(const char *text)
{
    const char *end = text;

    while (*end) {
        end++;
    }
    return end - text;
}
