#include "heap.h"
#include "resources.h"

void *load_rom_block(u32 offset, u32 size)
{
    void *block = resource_allocate(size);

    if (block) {
        resource_rom_transfer(offset, block, size);
    }
    return block;
}
