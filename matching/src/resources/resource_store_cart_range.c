#include "heap.h"

void invalidate_data_cache(void *address, s32 bytes);
void resource_store_cart_word(u32 offset, u32 value);

void resource_store_cart_range(u32 *src, u32 offset, u32 bytes)
{
    invalidate_data_cache(src, bytes);
    while (bytes) {
        resource_store_cart_word(offset, *src++);
        offset += 4;
        bytes -= 4;
    }
}
