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
        handle = gAlternateSampleHandle;
        address &= 0xFFFFFF;
        address += 0x140000;
    } else {
        if (gAudioWorkerFlags & 1) {
            return NULL;
        }
        handle = gSampleCartridgeHandle;
    }

    end = address + size;
    current = gActiveSamplePages;
    previous = NULL;
    while (current) {
        if (address < current->start) {
            break;
        }
        if (current->start + gSamplePageBytes >= end) {
            current->frames = 2;
            return current;
        }
        previous = current;
        current = current->next;
    }

    page = gFreeSamplePages;
    if (!page) {
        return gActiveSamplePages;
    }
    gFreeSamplePages = page->next;
    if (previous) {
        page->next = previous->next;
        if (page->next) {
            page->next->previous = page;
        }
        page->previous = previous;
        previous->next = page;
    } else {
        page->previous = NULL;
        page->next = gActiveSamplePages;
        if (page->next) {
            page->next->previous = page;
        }
        gActiveSamplePages = page;
    }

    page->start = address & ~1;
    page->frames = 2;
    message = &gSampleDmaRequests[gSampleDmaRequestCount++];
    message->priority = 0;
    message->reply = &gSampleDmaReplyQueue;
    message->dram = page->data;
    message->device = page->start;
    message->size = gSamplePageBytes;
    pi_submit_request(handle, message, 0);
    return page;
}
