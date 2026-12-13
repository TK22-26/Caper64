#pragma once
#include "bridge.hpp"
#include <initializer_list>

namespace recovered::score {
using Word=uint32_t;
constexpr Word globals=revision(0x800b0604,0x800b0664);
constexpr Word tracks=globals+8, extraTracks=globals+12;
constexpr Word trackSize=316;
constexpr Word transposeTable=revision(0x80093f58,0x80093fb8);
struct Frame : Memory {
    recomp_context& cpu;
    const Word frame, size, offset, slots;
    Frame(uint8_t* ram,recomp_context* c,const char* caller,Word bytes,Word count,Word begin=16)
        :Memory{ram,caller}, cpu(*c),frame(Word(c->r29)-bytes),size(bytes),offset(begin),slots(count) {
        c->r29=extend(frame);
        Word at=frame+offset;
        for (Word i=0;i<slots;++i) put32(at+4*i,saved(i));
        put32(at+4*slots,c->r31);
    }
    gpr& saved(Word i) {
        auto& c=cpu;
        gpr* regs[]={&c.r16,&c.r17,&c.r18,&c.r19,&c.r20,&c.r21,&c.r22,&c.r23,&c.r30};
        return *regs[i];
    }
    void call(Word pc) { invoke(pc,ram,&cpu); }
    void finish() {
        const Word at=frame+offset;
        cpu.r31=extend(u32(at+4*slots));
        for (Word i=slots;i;--i) saved(i-1)=extend(u32(at+4*(i-1)));
        cpu.r29=extend(frame+size);
    }
};
inline double constant(Memory m,Word at) {
    return std::bit_cast<double>(load_doubleword(m.ram,extend(at),0));
}
}
