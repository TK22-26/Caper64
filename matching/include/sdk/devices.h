#ifndef CAPER64_SDK_DEVICES_H
#define CAPER64_SDK_DEVICES_H

#include "sdk/messages.h"
#include "sdk/hardware.h"

typedef struct {
    u32 error;
    u8 *dram;
    void *correction;
    u32 sectorSize;
    u32 reserved[5];
} DiskBlock;

typedef struct {
    u32 command;
    u16 mode;
    u16 block;
    s32 sector;
    u32 device;
    u32 control;
    u32 sequence;
    DiskBlock blocks[2];
} DiskTransfer;

typedef struct PiHandle PiHandle;
struct PiHandle {
    PiHandle *next;
    u8 type;
    u8 latency;
    u8 pageSize;
    u8 release;
    u8 pulse;
    u8 domain;
    u32 base;
    u32 speed;
    DiskTransfer transfer;
};

typedef struct {
    u16 type;
    u8 priority;
    u8 status;
    MessageQueue *reply;
    void *dram;
    u32 device;
    u32 size;
    PiHandle *handle;
} DeviceMessage;

typedef struct {
    s32 active;
    Thread *thread;
    MessageQueue *commands;
    MessageQueue *events;
    MessageQueue *access;
    s32 (*dma)(s32 direction, u32 device, void *dram, u32 size);
    s32 (*handleDma)(PiHandle *handle, s32 direction, u32 device, void *dram, u32 size);
} DeviceManager;

enum {
    DEVICE_LOOPBACK = 10,
    DEVICE_READ = 11,
    DEVICE_WRITE = 12,
    VIDEO_RETRACE = 13,
    VIDEO_TIMER = 14,
    DEVICE_HANDLE_READ = 15,
    DEVICE_HANDLE_WRITE = 16
};

#endif
