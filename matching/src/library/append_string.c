#include "common.h"

char *copy_string(char *destination, const char *source);

char *append_string(char *destination, const char *source)
{
    char *end = destination;
    u32 word;

    while ((u32)end & 3) {
        if (!*end) {
            goto append;
        }
        end++;
    }
    for (;;) {
        word = *(u32 *)end;
        if (!(word & 0xFF000000)) {
            break;
        }
        if (!(word & 0x00FF0000)) {
            end++;
            break;
        }
        if (!(word & 0x0000FF00)) {
            end += 2;
            break;
        }
        if (!(word & 0x000000FF)) {
            end += 3;
            break;
        }
        end += 4;
    }
append:
    copy_string(end, source);
    return destination;
}
