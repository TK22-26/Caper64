#include "sequence/mixer.h"

void age_sample_cache(void)
{
    void *message;
    SamplePage *page;

    while (D_800B06D8) {
        receive_message(&D_800B06E0, &message, NO_BLOCK);
        D_800B06D8--;
    }

    page = D_800B06C0;
    while (page) {
        if (--page->frames == 0) {
            SamplePage *next = page->next;
            if (next) {
                next->previous = page->previous;
            }
            if (page->previous) {
                page->previous->next = page->next;
            } else {
                D_800B06C0 = page->next;
            }
            page->previous = NULL;
            page->next = D_800B06C4;
            D_800B06C4 = page;
            page = next;
        } else {
            page = page->next;
        }
    }
}
