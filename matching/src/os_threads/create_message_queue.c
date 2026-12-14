#include "common.h"
#include "sdk/messages.h"

void create_message_queue(MessageQueue *queue, void **items, s32 capacity)
{
    queue->readers = &gThreadTail;
    queue->writers = &gThreadTail;
    queue->count = 0;
    queue->first = 0;
    queue->capacity = capacity;
    queue->items = items;
}
