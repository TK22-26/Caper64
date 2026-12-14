#ifndef CAPER64_SDK_HARDWARE_H
#define CAPER64_SDK_HARDWARE_H

#include "common.h"

#define SP_MEMORY (*(volatile u32 *)0xA4040000)
#define SP_DRAM   (*(volatile u32 *)0xA4040004)
#define SP_READ   (*(volatile u32 *)0xA4040008)
#define SP_WRITE  (*(volatile u32 *)0xA404000C)
#define SP_STATUS (*(volatile u32 *)0xA4040010)
#define SP_PC     (*(volatile u32 *)0xA4080000)
#define DP_START  (*(volatile u32 *)0xA4100000)
#define DP_END    (*(volatile u32 *)0xA4100004)
#define DP_STATUS (*(volatile u32 *)0xA410000C)
#define AI_ADDRESS (*(volatile u32 *)0xA4500000)
#define AI_LENGTH (*(volatile u32 *)0xA4500004)
#define AI_DAC_RATE (*(volatile u32 *)0xA4500010)
#define AI_BIT_RATE (*(volatile u32 *)0xA4500014)
#define AI_STATUS (*(volatile u32 *)0xA450000C)
#define PI_DRAM   (*(volatile u32 *)0xA4600000)
#define PI_CART   (*(volatile u32 *)0xA4600004)
#define PI_READ   (*(volatile u32 *)0xA4600008)
#define PI_WRITE  (*(volatile u32 *)0xA460000C)
#define PI_STATUS (*(volatile u32 *)0xA4600010)
#define SI_DRAM   (*(volatile u32 *)0xA4800000)
#define SI_READ   (*(volatile u32 *)0xA4800004)
#define SI_WRITE  (*(volatile u32 *)0xA4800010)
#define SI_STATUS (*(volatile u32 *)0xA4800018)

enum { DMA_READ = 0, DMA_WRITE = 1 };

extern u32 gRomBase;

void write_back_data_cache(void *address, s32 size);
void invalidate_data_cache(void *address, s32 size);
s32 start_pi_transfer(s32 direction, u32 device, void *dram, u32 size);
s32 start_rsp_transfer(s32 direction, u32 sp, void *dram, u32 size);
s32 submit_display_list(void *list, u64 size);
s32 serial_start_dma(s32 direction, void *buffer);
s32 rsp_transfer_busy(void);
u32 read_rsp_status(void);
void write_rsp_status(u32 value);
s32 reset_rsp_pc(void);
s32 set_rsp_pc(u32 pc);
s32 display_list_busy(void);
s32 serial_busy(void);
s32 audio_queue_full(void);
u32 guest_physical_address(void *address);

void write_back_all_data_cache(void);

u32 probe_virtual_address(void *address);
void handle_exception(void);
u32 read_cpu_status(void);
u32 read_interrupt_cause(void);
void set_cpu_status(u32 status);
u32 exchange_fp_control(u32 control);
void set_watchpoint(u32 address);
s32 serial_read(u32 address, u32 *value);
s32 serial_write(u32 address, u32 value);
void invalidate_instruction_cache(void *address, s32 size);
void unmap_user_pages(void);
void map_debug_port(void);
void initialize_console(void);

#endif
