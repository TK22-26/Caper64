#include "mix_buffers.hpp"

namespace recovered {
using namespace player;
namespace {
struct VoicePool : mix::Mixer {
    using Mixer::Mixer;

    // Reuse a retired voice before taking an idle one. An active voice can
    // only be stolen when it has finished fading and has equal or lower priority.
    bool select(Address output,int priority) const {
        const Address driver=base();
        Address voice=mem.u32(driver+mix::bus::retired);
        if(!voice) voice=mem.u32(driver+mix::bus::freeList);
        if(voice) {
            mem.put32(output,voice);
            cpu.r6=extend(output);
            call(mix::remove,{voice});
            call(mix::insert,{voice,base()+mix::bus::playing});
            return false;
        }
        bool found=false;
        for(voice=mem.u32(driver+mix::bus::playing);voice;voice=mem.u32(voice)) {
            const int current=mem.s16(mem.u32(voice+8)+0x16);
            cpu.r3=extend(Word(current));
            if(priority<current || mem.u32(voice+0x88)) continue;
            mem.put32(output,voice);
            priority=mem.s16(mem.u32(voice+8)+0x16);
            found=true;
        }
        return found;
    }

    // A stolen voice is muted over two blocks, then restarted after a
    // third. The update chain uses absolute mixer time stamps.
    void fade(Address owner,Address slot,Address voice) const {
        constexpr Word restartDelay=3*mix::samples;
        const Address previous=mem.u32(voice+8);
        mem.put32(voice+0x88,restartDelay);
        mem.put32(previous+8,0);
        mem.put32(voice+8,owner);
        mem.put32(owner+8,voice);
        const Address fade=call(mix::reserve,{voice});
        const Word time=mem.u32(base()+mix::bus::nextUpdate);
        cpu.r3=extend(time);
        mem.put16(fade+8,11);
        mem.put32(fade+12,0);
        mem.put32(fade+16,2*mix::samples);
        mem.put32(fade+4,time);
        call(mix::queue,{mem.u32(owner+8),3,fade});
        if(const Address restart=call(mix::reserve)) {
            const Address driver=base(), source=mem.u32(slot);
            const Word now=mem.u32(driver+mix::bus::nextUpdate), offset=mem.u32(source+0x88);
            mem.put16(restart+8,15);
            mem.put32(restart,0);
            cpu.r3=extend(now+offset);
            mem.put32(restart+4,now+offset);
            call(mix::queue,{mem.u32(owner+8),3,restart});
        }
    }

    bool allocate(Address owner,Address config) const {
        const Address slot=frame.sp+0x10;
        const Word priority=mem.u16(config);
        mem.put32(slot,0);
        mem.put16(owner+0x16,uint16_t(priority));
        const Word bus=mem.u8(config+4);
        mem.put32(owner+12,0);
        mem.put16(owner+0x1A,uint16_t(bus));
        const Word options=mem.u16(config+2);
        mem.put16(owner+0x14,0);
        mem.put32(owner+8,0);
        mem.put16(owner+0x18,uint16_t(options));
        const bool stolen=call(mix::engine(0x80070848),{slot,Word(mem.s16(config))})!=0;
        const Address voice=mem.u32(slot);
        if(voice) {
            if(stolen) fade(owner,slot,voice);
            else {
                mem.put32(voice+0x88,0);
                mem.put32(voice+8,owner);
                mem.put32(owner+8,voice);
            }
        }
        return mem.u32(slot)!=0;
    }
};
}

void allocate_mixer_voice(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x18,{Frame::ra,Frame::s0});
    ctx->r2=VoicePool(frame).allocate(Word(ctx->r4),Word(ctx->r5));
}

void select_mixer_voice(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::ra,Frame::s1,Frame::s0});
    ctx->r2=VoicePool(frame).select(Word(ctx->r4),int16_t(ctx->r5));
}
} // namespace recovered
