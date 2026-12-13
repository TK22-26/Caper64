#pragma once
#include "bridge.hpp"

namespace recovered::mixer {
using Word=uint32_t;
constexpr Word library=revision(0x80090600,0x80090660);
constexpr Word driver=library+4;
constexpr Word arena=revision(0x800b0870,0x800b08d0);
constexpr Word frameLengths=arena+16;
constexpr Word adjustment=revision(0x80090350,0x800903b0);
constexpr Word constants=revision(0x80094110,0x80094170);
constexpr Word interruptTable=constants+32;
constexpr Word interruptMask=revision(0x80091b70,0x80091bd0);

// Most mixer calls spill a contiguous set of preserved registers and the
// return address. Some leave padding or outgoing arguments below the spills.
struct Call : Memory {
    recomp_context& cpu;
    Word base, bytes, first, count;
    Call(uint8_t* ram,recomp_context* c,const char* fn,Word size,Word regs,Word offset=16)
        :Memory{ram,fn},cpu(*c),base(Word(c->r29)-size),bytes(size),first(offset),count(regs) {
        c->r29=extend(base);
        if (count>=1) put32(base+first,c->r16);
        if (count>=2) put32(base+first+4,c->r17);
        if (count>=3) put32(base+first+8,c->r18);
        if (count>=4) put32(base+first+12,c->r19);
        if (count>=5) put32(base+first+16,c->r20);
        if (count>=6) put32(base+first+20,c->r21);
        if (count>=7) put32(base+first+24,c->r22);
        if (count>=8) put32(base+first+28,c->r23);
        if (count>=9) put32(base+first+32,c->r30);
        put32(base+first+4*count,c->r31);
    }
    void call(Word pc) { invoke(pc,ram,&cpu); }
    void finish() {
        cpu.r31=extend(u32(base+first+4*count));
        if (count>=9) cpu.r30=extend(u32(base+first+32));
        if (count>=8) cpu.r23=extend(u32(base+first+28));
        if (count>=7) cpu.r22=extend(u32(base+first+24));
        if (count>=6) cpu.r21=extend(u32(base+first+20));
        if (count>=5) cpu.r20=extend(u32(base+first+16));
        if (count>=4) cpu.r19=extend(u32(base+first+12));
        if (count>=3) cpu.r18=extend(u32(base+first+8));
        if (count>=2) cpu.r17=extend(u32(base+first+4));
        if (count>=1) cpu.r16=extend(u32(base+first));
        cpu.r29=extend(base+bytes);
    }
};
} // namespace recovered::mixer
