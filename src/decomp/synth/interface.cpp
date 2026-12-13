#include "mixer.hpp"
namespace recovered {
using namespace mixer;
namespace {
constexpr auto queue=revision(0x800bb470,0x800bb4d0);
constexpr auto slot=revision(0x800b1a60,0x800b1ac0);
constexpr auto initialized=revision(0x80090650,0x800906b0);
constexpr auto piManager=revision(0x80090610,0x80090670);
constexpr auto aiClock=revision(0x80091b68,0x80091bc8);
constexpr auto aiWrap=revision(0x80090660,0x800906c0);
constexpr auto send=revision(0x80076800,0x80076850);
constexpr auto jam=revision(0x80076590,0x800765e0);

void release_access(Call& f) {
    f.cpu.r4=extend(queue);
    f.cpu.r5=f.cpu.r6=0;
    f.call(send);
}
void initialize_access(Call& f) {
    auto& c=f.cpu;
    f.put32(initialized,1);
    c.r2=1;
    c.r4=extend(queue); c.r5=extend(slot); c.r6=1;
    f.call(revision(0x80076560,0x800765b0));
    release_access(f);
}
} // namespace
void initialize_pi_access(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,1);
    c->r16=extend(queue);
    initialize_access(f);
    f.finish();
}
void acquire_pi_access(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(initialized));
    Call f(ram,c,__func__,32,0,24);
    if (!c->r2) initialize_access(f);
    c->r4=extend(queue); c->r5=extend(f.base+16); c->r6=1;
    f.call(revision(0x800766d0,0x80076720));
    f.finish();
}
void release_pi_access(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,0);
    release_access(f);
    f.finish();
}
void submit_pi_dma(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,1);
    const Word request=c->r4;
    c->r16=c->r4;
    c->r4=extend(f.u32(f.base+40));
    const auto present=f.u32(piManager);
    const auto size=f.u32(f.base+44);
    c->r3=extend(f.u32(f.base+48));
    if (!present) c->r2=extend(~0u);
    else {
        f.put16(request,c->r6 ? 12 : 11);
        f.put8(request+2,c->r5);
        f.put32(request+4,c->r3); f.put32(request+8,c->r4);
        f.put32(request+12,c->r7); f.put32(request+16,size); f.put32(request+20,0);
        const bool urgent=c->r5==1;
        c->r2=1;
        f.call(revision(0x8007c510,0x8007c570));
        c->r4=c->r2; c->r5=c->r16; c->r6=0;
        f.call(urgent?jam:send);
    }
    f.finish();
}

void ai_buffer_length(uint8_t* ram,recomp_context* c) {
    c->r2=extend(Memory{ram,__func__}.u32(0xa4500004));
}
void ai_status(uint8_t* ram,recomp_context* c) {
    c->r2=extend(Memory{ram,__func__}.u32(0xa450000c));
}
void configure_ai_frequency(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto clock=m.s32(aiClock);
    double requested=int32_t(c->r4);
    if (requested<0) {
        c->f0.u64=load_doubleword(ram,extend(revision(0x800941d0,0x80094230)),0);
        requested+=c->f0.d;
    }
    const float period=float(clock)/float(requested)+0.5f;
    constexpr float high=2147483648.f;
    const bool wide=period>=high;
    c->f0.fl=wide?period-high:high;
    if (!wide) c->f0.u32l=TRUNC_W_S(period);
    const Word divisor=wide ? Word(TRUNC_W_S(c->f0.fl))|0x80000000u : c->f0.u32l;
    c->r5=extend(divisor);
    c->r2=extend(~0u);
    if (divisor<132) return;
    const auto product=uint64_t(divisor)*0x3e0f83e1;
    c->r7=extend(product>>32);
    const Word bits=Word(product>>36)&255;
    c->r6=bits>16?16:Word(product>>36);
    m.put32(0xa4500010,divisor-1);
    const auto base=m.s32(aiClock);
    c->r3=extend((c->r6&255)-1);
    c->r4=extend(0xa4500014);
    m.put32(c->r4,c->r3);
    c->r2=extend(int64_t(base)/int32_t(divisor));
}
void queue_ai_buffer(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,32,2);
    c->r16=c->r4; c->r17=c->r5;
    f.call(revision(0x8007c810,0x8007c870));
    if (c->r2) c->r2=extend(~0u);
    else {
        // The audio interface needs an address correction immediately after
        // a DMA ending at an 8 KiB boundary.
        c->r4=extend(c->r16-(f.u8(aiWrap)?0x2000:0));
        c->r2=1;
        f.put8(aiWrap,((c->r16+c->r17)&0x1fff)==0);
        f.call(revision(0x80076190,0x800761e0));
        c->r4=c->r2; c->r2=0;
        c->r3=extend(0xa4500000); c->r5=extend(0xa4500004);
        f.put32(c->r3,c->r4); f.put32(c->r5,c->r17);
    }
    f.finish();
}
} // namespace recovered
