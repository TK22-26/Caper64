#include "trig_table.h"

s16 cosine_q12(s32 angle)
{
    return D_80089EE0[angle & 0xFFF].cosine;
}
