#include "common.h"

void swap_records(u32 size, u8 *a, u8 *b)
{
    while (size != 0) {
        u8 first = *a;
        *a = *b;
        *b = first;
        a++;
        b++;
        size--;
    }
}
