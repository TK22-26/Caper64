#include "common.h"
#include "game_strings.h"

s32 compare_strings(const char *first, const char *second)
{
    const u8 *a = (const u8 *)first;
    const u8 *b = (const u8 *)second;
    u32 difference;
    u32 left;
    u32 right;

    if (((u32)a - (u32)b) & 3) {
        for (;;) {
            left = *a++;
            difference = left - *b++;
            if (difference || !left) {
                return difference;
            }
        }
    }
    while ((u32)a & 3) {
        left = *a++;
        difference = left - *b++;
        if (difference || !left) {
            return difference;
        }
    }
    for (;;) {
        left = *(const u32 *)a;
        a += 4;
        right = *(const u32 *)b;
        b += 4;
        difference = left - right;
        if (difference) {
            /* Exclude bytes after the first terminator in this word. */
            if (!(left & 0xFF000000)) {
                difference = 0xFF000000;
            } else if (!(left & 0x00FF0000)) {
                difference = 0xFFFF0000;
            } else if (!(left & 0x0000FF00)) {
                difference = 0xFFFFFF00;
            } else {
                return difference;
            }
            return (left & difference) - (right & difference);
        }
        if (!(left << 24) || !(left & 0xFF00) ||
            !(left & 0xFF0000) || !(left & 0xFF000000)) {
            return difference;
        }
    }
}
