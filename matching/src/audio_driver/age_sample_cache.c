#include "sequence/mixer.h"

void age_sample_cache(void)
{
    void *message;
    SamplePage *page;

    while (gSampleDmaRequestCount) {
        receive_message(&gSampleDmaReplyQueue, &message, NO_BLOCK);
        gSampleDmaRequestCount--;
    }

    page = gActiveSamplePages;
    while (page) {
        if (--page->frames == 0) {
            SamplePage *next = page->next;
            if (next) {
                next->previous = page->previous;
            }
            if (page->previous) {
                page->previous->next = page->next;
            } else {
                gActiveSamplePages = page->next;
            }
            page->previous = NULL;
            page->next = gFreeSamplePages;
            gFreeSamplePages = page;
            page = next;
        } else {
            page = page->next;
        }
    }
}
