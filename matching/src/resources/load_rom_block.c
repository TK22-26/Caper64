#include "heap.h"

void resource_rom_transfer(u32 offset, void *dest, u32 size);

void *load_rom_block(u32 offset, u32 size)
{
    void *block = resource_allocate(size);

    if (block) {
        resource_rom_transfer(offset, block, size);
    }
    return block;
}
