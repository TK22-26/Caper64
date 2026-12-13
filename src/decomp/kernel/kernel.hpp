#pragma once
#include "bridge.hpp"
#include <initializer_list>

namespace recovered::kernel {
using Word=uint32_t;
constexpr Word runQueue=revision(0x80090978,0x800909d8);
constexpr Word allThreads=runQueue+4;
constexpr Word running=runQueue+8;
constexpr Word timerRoot=runQueue+24;
constexpr Word viCurrent=revision(0x80091c60,0x80091cc0);
constexpr Word timeBase=revision(0x800bb048,0x800bb0a8);
constexpr Word lastRetrace=revision(0x800b2f8c,0x800b2fec);
constexpr Word retraces=revision(0x800b58f0,0x800b5950);
constexpr Word lastCompare=revision(0x800bbab4,0x800bbb14);

constexpr Word disableIrq=revision(0x8007c320,0x8007c380);
constexpr Word restoreIrq=revision(0x8007c390,0x8007c3f0);
constexpr Word readCount=revision(0x8007d860,0x8007d8c0);
constexpr Word setCompare=revision(0x8007d880,0x8007d8e0);
constexpr Word insertTimer=revision(0x80077f80,0x80077fd0);
constexpr Word armCompare=revision(0x80077f00,0x80077f50);
constexpr Word enqueue=revision(0x8007c134,0x8007c194);
constexpr Word dispatch=revision(0x8007c194,0x8007c1f4);
constexpr Word saveThread=revision(0x8007c02c,0x8007c08c);

// OS calls share a guest ABI with the unrecovered parts of the game.
// The stack is also visible to interrupt dispatch and to comparison fixtures.
struct Frame : Memory {
    recomp_context& cpu;
    Word base, size;
    Frame(uint8_t* ram,recomp_context* c,Word bytes,const char* name)
        :Memory{ram,name},cpu(*c),base(Word(c->r29)-bytes),size(bytes) {
        cpu.r29=extend(base);
    }
    void call(Word pc) { invoke(pc,ram,&cpu); }
    void save(Word at,gpr reg) { put32(base+at,reg); }
    void load(Word at,gpr& reg) { reg=extend(u32(base+at)); }
    void push(Word count) {
        save(16,cpu.r16);
        if (count>=2) save(20,cpu.r17);
        if (count>=3) save(24,cpu.r18);
        if (count>=4) save(28,cpu.r19);
        if (count>=5) save(32,cpu.r20);
        save(size-4,cpu.r31);
    }
    void pop(Word count) {
        load(size-4,cpu.r31);
        if (count>=5) load(32,cpu.r20);
        if (count>=4) load(28,cpu.r19);
        if (count>=3) load(24,cpu.r18);
        if (count>=2) load(20,cpu.r17);
        load(16,cpu.r16);
        cpu.r29=extend(base+size);
    }
    uint64_t pair(Word at) const {
        const auto high=u32(at);
        return (uint64_t(high)<<32)|u32(at+4);
    }
    void putPair(Word at,uint64_t value) const {
        put32(at,value>>32);
        put32(at+4,value);
    }
};
} // namespace recovered::kernel
