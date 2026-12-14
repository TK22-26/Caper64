#include "trig_table.h"

s16 sine_q12(s32 angle)
{
    return gSinCosTableQ12[angle & 0xFFF].sine;
}
