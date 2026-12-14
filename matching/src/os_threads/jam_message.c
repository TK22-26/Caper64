#include "common.h"
#include "sdk/messages.h"

s32 jam_message(MessageQueue *queue, void *item, s32 block)
{
    u32 mask = disable_interrupts();

    while (queue->count >= queue->capacity) {
        if (block != BLOCK) {
            restore_interrupts(mask);
            return -1;
        }
        RUNNING_THREAD->state = THREAD_WAITING;
        save_thread_context(&queue->writers);
    }

    queue->first = (queue->first + queue->capacity - 1) % queue->capacity;
    queue->items[queue->first] = item;
    queue->count++;
    if (queue->readers->next != NULL) {
        start_thread(pop_thread(&queue->readers));
    }
    restore_interrupts(mask);
    return 0;
}
