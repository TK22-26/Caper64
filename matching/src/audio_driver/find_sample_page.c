#include "sequence/mixer.h"

SamplePage *find_sample_page(u32 address, u32 size)
{
    PiHandle *handle;
    SamplePage *page;
    SamplePage *current;
    SamplePage *previous;
    DeviceMessage *message;
    u32 end;

    if ((address & 0xFF000000) == 0xFF000000) {
        handle = D_800B5948;
        address &= 0xFFFFFF;
        address += 0x140000;
    } else {
        if (D_800BBB1C & 1) {
            return NULL;
        }
        handle = D_800B06F8;
    }

    end = address + size;
    current = D_800B06C0;
    previous = NULL;
    while (current) {
        if (address < current->start) {
            break;
        }
        if (current->start + D_800B06D4 >= end) {
            current->frames = 2;
            return current;
        }
        previous = current;
        current = current->next;
    }

    page = D_800B06C4;
    if (!page) {
        return D_800B06C0;
    }
    D_800B06C4 = page->next;
    if (previous) {
        page->next = previous->next;
        if (page->next) {
            page->next->previous = page;
        }
        page->previous = previous;
        previous->next = page;
    } else {
        page->previous = NULL;
        page->next = D_800B06C0;
        if (page->next) {
            page->next->previous = page;
        }
        D_800B06C0 = page;
    }

    page->start = address & ~1;
    page->frames = 2;
    message = &D_800B06CC[D_800B06D8++];
    message->priority = 0;
    message->reply = &D_800B06E0;
    message->dram = page->data;
    message->device = page->start;
    message->size = D_800B06D4;
    pi_submit_request(handle, message, 0);
    return page;
}
