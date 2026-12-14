#include "common.h"

extern s32 D_80086DDC[];

void toggle_button_code(u32 index)
{
    D_80086DDC[index] = !D_80086DDC[index];
}
