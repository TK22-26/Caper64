#pragma once
#include <cstdint>
#include <cstdio>
#include <span>
#include "scooby/boot_devices.hpp"
enum class RspExitReason { Broke, ImemOverrun, UnhandledJumpTarget };
RspExitReason scooby_audio_probe(uint8_t* rdram,uint32_t ucode_addr);
uint32_t audio_dmem_read(uint32_t at,unsigned size);
void audio_dmem_write(uint32_t at,unsigned size,uint32_t value);
void audio_dma(uint32_t& dmem,uint32_t& dram,uint32_t length,bool read);
void audio_status(uint32_t value);
void audio_semaphore();
void audio_step();
struct AudioExecution { uint64_t instructions=0, dma_reads=0, dma_writes=0, bytes_written=0; };
AudioExecution execute_audio(scooby::BootDevices& devices,std::span<uint8_t> ram,
                             std::span<const uint8_t> expected_text);
#ifdef SCOOBY_AUDIO_GENERATED
#define S32(x) static_cast<int32_t>(x)
#define U32(x) static_cast<uint32_t>(x)
#define RSP_SIGNED(x) S32(x)
#define RSP_ADD32(a,b) (U32(a)+U32(b))
#define RSP_SUB32(a,b) (U32(a)-U32(b))
#define RSP_MEM_BU(o,b) audio_dmem_read(U32(o)+U32(b),1)
#define RSP_MEM_H_LOAD(o,b) U32(static_cast<int16_t>(audio_dmem_read(U32(o)+U32(b),2)))
#define RSP_MEM_W_LOAD(o,b) audio_dmem_read(U32(o)+U32(b),4)
#define RSP_MEM_H_STORE(o,b,v) audio_dmem_write(U32(o)+U32(b),2,U32(v))
#define RSP_MEM_W_STORE(o,b,v) audio_dmem_write(U32(o)+U32(b),4,U32(v))
#define SET_DMA_MEM(v) (dma_mem_address=U32(v))
#define SET_DMA_DRAM(v) (dma_dram_address=U32(v))
#define DO_DMA_READ(v) audio_dma(dma_mem_address,dma_dram_address,U32(v),true)
#define DO_DMA_WRITE(v) audio_dma(dma_mem_address,dma_dram_address,U32(v),false)
#endif
