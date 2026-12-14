#include "common.h"

char *find_string_byte(char *text, s32 value)
{
    const char c = value;

    while (*text != c) {
        if (!*text) {
            return NULL;
        }
        text++;
    }
    return text;
}
