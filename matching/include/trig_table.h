#ifndef CAPER_TRIG_TABLE_H
#define CAPER_TRIG_TABLE_H

#include "common.h"

/* One full turn occupies 4096 samples, with sine and cosine stored together. */
typedef struct {
    s16 sine, cosine;
} Q12Angle;

extern Q12Angle gSinCosTableQ12[];

#endif
