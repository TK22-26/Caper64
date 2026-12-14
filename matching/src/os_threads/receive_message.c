#include "common.h"
#include "sdk/messages.h"

s32 receive_message(MessageQueue *queue, void **out, s32 block)
{
    u32 mask = disable_interrupts();

    while (!queue->count) {
        if (block == NO_BLOCK) {
            restore_interrupts(mask);
            return -1;
        }
        gRunningThread->state = THREAD_WAITING;
        save_thread_context(&queue->readers);
    }

    if (out != NULL) {
        *out = queue->items[queue->first];
    }
    queue->first = (queue->first + 1) % queue->capacity;
    queue->count--;
    if (queue->writers->next != NULL) {
        start_thread(pop_thread(&queue->writers));
    }
    restore_interrupts(mask);
    return 0;
}
