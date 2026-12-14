#ifndef CAPER64_SDK_SERIAL_H
#define CAPER64_SDK_SERIAL_H

#include "sdk/messages.h"

extern MessageQueue gSerialLock;
extern void *gSerialLockMessages[1];
extern s32 gSerialLockReady;

void create_serial_lock(void);
void acquire_serial_lock(void);
void release_serial_lock(void);

#endif
