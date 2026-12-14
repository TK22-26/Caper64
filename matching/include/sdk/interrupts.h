#ifndef CAPER64_SDK_INTERRUPTS_H
#define CAPER64_SDK_INTERRUPTS_H

extern u32 D_80091BD0;
u32 disable_interrupts(void);
void clear_interrupt_mask(u32 bits);
void enable_interrupt_mask(u32 bits);
void restore_interrupts(u32 mask);

#endif
