#include "common.h"
#include "sdk/audio.h"

void insert_audio_link(AudioLink *node, AudioLink *after)
{
    node->next = after->next;
    node->prev = after;
    if (after->next != NULL) {
        after->next->prev = node;
    }
    after->next = node;
}
