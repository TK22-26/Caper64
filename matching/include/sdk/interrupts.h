#ifndef CAPER64_SDK_INTERRUPTS_H
#define CAPER64_SDK_INTERRUPTS_H

#include "common.h"

extern u32 gGlobalInterruptMask;
u32 disable_interrupts(void);
void clear_interrupt_mask(u32 bits);
void enable_interrupt_mask(u32 bits);
void restore_interrupts(u32 mask);

u32 change_interrupt_mask(u32 mask);

#endif
