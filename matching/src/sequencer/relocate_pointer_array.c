#include "common.h"
#include "sequence/bank.h"

void relocate_pointer_array(u32 *words, u32 base, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++, words++) {
        if (*words) {
            *words += base;
        }
    }
}
