#ifndef CAPER64_SDK_PI_H
#define CAPER64_SDK_PI_H

#include "sdk/devices.h"

extern DeviceManager D_80090670;
extern PiHandle *D_8009068C;
extern PiHandle *D_80090690[2];
extern MessageQueue D_800BB4D0;
extern void *D_800B1AC0[1];
extern s32 D_800906B0;

#define PI_MANAGER D_80090670
#define PI_HANDLES D_8009068C
#define PI_LOCK D_800BB4D0
#define PI_BUFFER D_800B1AC0
#define PI_LOCK_READY D_800906B0

#define PI_LATENCY_1 (*(volatile u32 *)0xA4600014)
#define PI_PULSE_1   (*(volatile u32 *)0xA4600018)
#define PI_PAGE_1    (*(volatile u32 *)0xA460001C)
#define PI_RELEASE_1 (*(volatile u32 *)0xA4600020)
#define PI_LATENCY_2 (*(volatile u32 *)0xA4600024)
#define PI_PULSE_2   (*(volatile u32 *)0xA4600028)
#define PI_PAGE_2    (*(volatile u32 *)0xA460002C)
#define PI_RELEASE_2 (*(volatile u32 *)0xA4600030)

void pi_initialize_manager(s32 priority, MessageQueue *commands, void **items, s32 count);
void read_pi_timings(void);
s32 pi_handle_read_word(PiHandle *handle, u32 device, u32 *word);
s32 pi_handle_write_word(PiHandle *handle, u32 device, u32 word);
MessageQueue *active_callback_value(void);
void pi_device_worker(void *argument);
s32 pi_start_dma(PiHandle *handle, s32 direction, u32 device, void *dram, u32 size);
s32 submit_pi_dma(DeviceMessage *message, s32 priority, s32 direction, u32 device,
                  void *dram, u32 size, MessageQueue *reply);
void initialize_pi_access(void);
void acquire_pi_access(void);
void release_pi_access(void);

#endif
