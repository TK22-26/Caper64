#include "common.h"

void swap_records(u32 size, u8 *a, u8 *b);

void sort_records(u8 *base, u32 count, u32 size, s32 (*compare)(void *, void *))
{
    u8 *end;
    u8 *item;
    u8 *before;
    u32 gap;

    if (count < 2) {
        return;
    }
    if (count == 2) {
        if (compare(base, base + size) > 0) {
            swap_records(size, base, base + size);
        }
        return;
    }
    for (gap = 1; gap < count; gap = 2 * gap + 1) {
    }
    end = base + count * size;
    for (; (gap /= 2) > 0; ) {
        u32 step = gap * size;
        for (item = base + step; item < end; item += size) {
            for (before = item - step; before >= base && before < end; before -= step) {
                if (compare(before, before + step) <= 0) {
                    break;
                }
                swap_records(size, before, before + step);
            }
        }
    }
}
