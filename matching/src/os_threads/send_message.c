#include "common.h"
#include "sdk/messages.h"

s32 send_message(MessageQueue *queue, void *item, s32 block)
{
    s32 index;
    u32 mask = disable_interrupts();

    while (queue->count >= queue->capacity) {
        if (block != BLOCK) {
            restore_interrupts(mask);
            return -1;
        }
        RUNNING_THREAD->state = THREAD_WAITING;
        save_thread_context(&queue->writers);
    }

    index = (queue->first + queue->count) % queue->capacity;
    queue->items[index] = item;
    queue->count++;
    if (queue->readers->next != NULL) {
        start_thread(pop_thread(&queue->readers));
    }
    restore_interrupts(mask);
    return 0;
}
