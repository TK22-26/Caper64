#include "common.h"
#include "sdk/messages.h"

typedef struct {
    MessageQueue *queue;
    void *item;
} EventBinding;

extern EventBinding gEventBindings[];
extern s32 gPreNmiReceived;
extern s32 gPreNmiRegistered;

void register_event(s32 event, MessageQueue *queue, void *item)
{
    u32 mask = disable_interrupts();
    EventBinding *binding = &gEventBindings[event];

    binding->queue = queue;
    binding->item = item;
    if (event == 14) {
        if (gPreNmiReceived && !gPreNmiRegistered) {
            send_message(queue, item, NO_BLOCK);
        }
        gPreNmiRegistered = 1;
    }
    restore_interrupts(mask);
}
