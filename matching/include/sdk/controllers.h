#ifndef CAPER64_SDK_CONTROLLERS_H
#define CAPER64_SDK_CONTROLLERS_H

#include "sdk/serial.h"
#include "sdk/hardware.h"

typedef struct {
    u32 words[15];
    u32 status;
} PifBuffer;

typedef struct {
    u16 type;
    u8 status;
    u8 error;
} PadStatus;

typedef struct {
    u16 buttons;
    s8 x;
    s8 y;
    u8 error;
} PadInput;

typedef struct {
    u8 dummy;
    u8 tx;
    u8 rx;
    u8 command;
    u16 buttons;
    s8 x;
    s8 y;
} PadRead;

typedef struct {
    u8 dummy;
    u8 tx;
    u8 rx;
    u8 command;
    u8 typeLow;
    u8 typeHigh;
    u8 status;
    u8 end;
} PadQuery;

enum {
    PAD_QUERY = 0,
    PAD_READ = 1,
    PAD_READ_BLOCK = 2,
    PAD_WRITE_BLOCK = 3,
    PAD_END = 0xFE,
    PAD_NOP = 0xFF
};

extern PifBuffer D_800B32B0;
extern u8 D_800BB018;
extern u8 D_800BBA14;

#define PAD_BUFFER D_800B32B0
#define PAD_COUNT D_800BB018
#define PAD_COMMAND D_800BBA14
#define PAD_ERROR(reply) (((reply).rx & 0xC0) >> 4)

s32 initialize_controller_ports(MessageQueue *queue, u8 *connected, PadStatus *status);
s32 set_pad_count(u8 count);
s32 request_pad_read(MessageQueue *queue);
s32 request_pad_query(MessageQueue *queue);
void read_pad_status(PadStatus *status);
void build_pad_query(u8 command);
void build_pad_read(void);
void parse_pad_status(u8 *connected, PadStatus *status);
void parse_pad_input(PadInput *input);
u8 pak_address_crc(u16 address);
u8 pak_page_crc(const u8 *data);

#endif
