#include "common.h"
#include "sdk/interrupts.h"

void clear_interrupt_mask(u32 bits)
{
    u32 mask = disable_interrupts();
    D_80091BD0 &= ~bits | 0x401;
    restore_interrupts(mask);
}
