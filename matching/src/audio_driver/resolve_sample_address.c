#include "sequence/mixer.h"

u32 resolve_sample_address(u32 address, u32 size)
{
    SamplePage *page = find_sample_page(address, size);

    if (!page) {
        return guest_physical_address((void *)address);
    } else {
        if ((address & 0xFF000000) == 0xFF000000) {
            address &= 0xFFFFFF;
            address += 0x140000;
        }
        address = (u32)page->data + address - page->start;
    }
    return guest_physical_address((void *)address);
}
