#include "common.h"
#include "sdk/audio.h"

void remove_audio_link(AudioLink *node)
{
    if (node->next != NULL) {
        node->next->prev = node->prev;
    }
    if (node->prev != NULL) {
        node->prev->next = node->next;
    }
}
