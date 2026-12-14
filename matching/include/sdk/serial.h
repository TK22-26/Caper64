#ifndef CAPER64_SDK_SERIAL_H
#define CAPER64_SDK_SERIAL_H

#include "sdk/messages.h"

extern MessageQueue D_800C15B0;
extern void *D_800B1B10[1];
extern s32 D_800909C0;

#define SERIAL_LOCK D_800C15B0
#define SERIAL_BUFFER D_800B1B10
#define SERIAL_LOCK_READY D_800909C0

void create_serial_lock(void);
void acquire_serial_lock(void);
void release_serial_lock(void);

#endif
