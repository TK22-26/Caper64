#include "common.h"
#include "sdk/messages.h"

typedef struct {
    MessageQueue *queue;
    void *item;
} EventBinding;

extern EventBinding D_800C08C8[];
extern s32 D_80091BCC;
extern s32 D_800909A0;

void register_event(s32 event, MessageQueue *queue, void *item)
{
    u32 mask = disable_interrupts();
    EventBinding *binding = &D_800C08C8[event];

    binding->queue = queue;
    binding->item = item;
    if (event == 14) {
        if (D_80091BCC && !D_800909A0) {
            send_message(queue, item, NO_BLOCK);
        }
        D_800909A0 = 1;
    }
    restore_interrupts(mask);
}
