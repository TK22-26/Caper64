#include "screen_text.h"

u32 count_leading_spaces(const char *text, u32 length) {
    s32 leading = 1;
    u32 count = 0;

    while (count < length && leading) {
        if ((u8)*text == ' ') {
            text++;
            count++;
        } else {
            leading = 0;
        }
    }
    return count;
}
