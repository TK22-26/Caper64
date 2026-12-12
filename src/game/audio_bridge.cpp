// Synchronous RSP transport. Vector operations use the pinned ares subset.
#include "audio_bridge.h"
#include <algorithm>
#include <stdexcept>
namespace {
scooby::BootDevices* active=nullptr;
std::span<uint8_t> memory;
AudioExecution counters;
void check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
}
uint32_t audio_dmem_read(uint32_t at,unsigned size) {
    uint32_t v=0; for(unsigned i=0;i<size;++i) v=(v<<8)|active->rsp_memory[(at+i)&0xFFF]; return v;
}
void audio_dmem_write(uint32_t at,unsigned size,uint32_t value) {
    for(unsigned i=0;i<size;++i) active->rsp_memory[(at+i)&0xFFF]=uint8_t(value>>(8*(size-1-i)));
}
void audio_step() { check(++counters.instructions<=20000000,"RSP instruction budget exceeded"); }
void audio_status(uint32_t value) { check(active->write_word(0x04040010,value),"RSP status rejected"); }
void audio_semaphore() { active->write_word(0x0404001C,0); }
void audio_dma(uint32_t& dmem,uint32_t& dram,uint32_t length,bool read) {
    check(!(dmem&0x1000),"audio attempted IMEM DMA");
    const auto rows=((length>>12)&255)+1, bytes=((length&0xFFF)|7)+1;
    check(active->write_word(0x04040000,dmem) && active->write_word(0x04040004,dram) &&
          active->write_word(read?0x04040008:0x0404000C,length),"audio DMA out of range");
    active->read_word(0x04040000,dmem); active->read_word(0x04040004,dram);
    if(read) ++counters.dma_reads;
    else { ++counters.dma_writes; counters.bytes_written+=uint64_t(rows)*bytes; }
}
AudioExecution execute_audio(scooby::BootDevices& device,std::span<uint8_t> ram,
                             std::span<const uint8_t> expected_text) {
    check(!active,"nested audio task"); active=&device; memory=ram; counters={};
    try {
        check(audio_dmem_read(0xFC0,4)==2,"not an audio task");
        check(device.sp_pc==0,"audio boot PC differs");
        const auto text=audio_dmem_read(0xFD0,4)&0xFFFFFF;
        check(text<=ram.size() && expected_text.size()<=ram.size()-text,"audio text bounds");
        for(unsigned i=0;i<expected_text.size();++i) check(memory[(text+i)^3]==expected_text[i],"audio text identity differs");
        const auto data=audio_dmem_read(0xFD8,4)&0xFFFFFF, size=audio_dmem_read(0xFDC,4);
        check(size && size<=0xFC0 && data<=ram.size() && size<=ram.size()-data,"audio data bounds");
        uint32_t local=0, source=data; audio_dma(local,source,size-1,true);
        const auto exit=scooby_audio_probe(ram.data(),text);
        check(exit==RspExitReason::Broke,"audio did not reach BREAK");
        check(device.sp_status&0x200,"audio BREAK lacks task-done signal");
        device.sp_status|=3; device.rsp_started=false;
        if(device.sp_status&64) device.mi_interrupts|=1;
        active=nullptr; return counters;
    } catch(...) { active=nullptr; throw; }
}
