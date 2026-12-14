#include "common.h"

extern s32 gButtonCodeFlags[];

void toggle_button_code(u32 index)
{
    gButtonCodeFlags[index] = !gButtonCodeFlags[index];
}
