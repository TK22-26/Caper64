#include "common.h"
#include "resources.h"

void resource_store_cart_word(u32 offset, u32 value)
{
    offset += 0xB0000000;
    do {} while (*(volatile u32 *)0xA4600010 & 3);
    offset &= 0xBFFFFFFC;
    *(volatile u32 *)offset = value;
}
