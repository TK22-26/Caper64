#include "common.h"
#include "sdk/interrupts.h"

void enable_interrupt_mask(u32 bits)
{
    u32 mask = disable_interrupts();
    gGlobalInterruptMask |= bits;
    restore_interrupts(mask);
}
