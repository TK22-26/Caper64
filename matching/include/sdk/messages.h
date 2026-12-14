#ifndef CAPER64_SDK_MESSAGES_H
#define CAPER64_SDK_MESSAGES_H

#include "sdk/kernel.h"

typedef struct {
    Thread *readers;
    Thread *writers;
    s32 count;
    s32 first;
    s32 capacity;
    void **items;
} MessageQueue;

enum { NO_BLOCK = 0, BLOCK = 1 };

void create_message_queue(MessageQueue *queue, void **items, s32 capacity);
s32 receive_message(MessageQueue *queue, void **out, s32 block);
s32 jam_message(MessageQueue *queue, void *item, s32 block);
s32 send_message(MessageQueue *queue, void *item, s32 block);
void register_event(s32 event, MessageQueue *queue, void *item);

#endif
