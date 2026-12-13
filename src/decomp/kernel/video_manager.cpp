#include "kernel.hpp"

namespace recovered {
using namespace kernel;
namespace {
constexpr auto viManager=revision(0x800909a0,0x80090a00);
constexpr auto eventQueue=revision(0x800b2c80,0x800b2ce0);
constexpr auto thread=revision(0x800b1ac8,0x800b1b28);
constexpr auto eventDelay=thread-8;
constexpr auto makeQueue=revision(0x80076560,0x800765b0);
constexpr auto registerEvent=revision(0x80076930,0x80076980);
constexpr auto setPriority=revision(0x80077930,0x80077980);
constexpr auto getContext=revision(0x8007ddf0,0x8007de50);
constexpr auto swapBuffers=revision(0x800787d0,0x80078820);
constexpr auto physical=revision(0x80076190,0x800761e0);
constexpr auto viBase=0xa4400000u;
constexpr Word videoEvent=13, timerEvent=14;

void save(Frame& f) {
    auto& c=f.cpu;
    f.save(24,c.r16); f.save(28,c.r17); f.save(32,c.r18);
    f.save(36,c.r19); f.save(40,c.r20); f.save(44,c.r31);
}
void restore(Frame& f) {
    auto& c=f.cpu;
    f.load(44,c.r31); f.load(40,c.r20); f.load(36,c.r19);
    f.load(32,c.r18); f.load(28,c.r17); f.load(24,c.r16);
    c.r29=extend(f.base+48);
}
}
void create_video_manager(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,48,__func__);
    save(f);
    c->r20=extend(viManager);
    c->r2=extend(f.u32(viManager));
    c->r17=c->r4;
    if (!c->r2) {
        c->r18=extend(~0u);
        f.call(revision(0x80077d70,0x80077dc0));
        c->r19=extend(eventQueue);
        c->r4=c->r19; c->r5=extend(eventQueue+24); c->r6=5;
        f.put32(viManager+28,0);
        f.call(makeQueue);
        constexpr auto retrace=eventQueue+48, timer=eventQueue+72;
        f.put16(retrace,videoEvent); f.put8(retrace+2,0); f.put32(retrace+4,0);
        f.put16(timer,timerEvent); f.put8(timer+2,0); f.put32(timer+4,0);
        c->r16=extend(timer); c->r2=timerEvent;
        c->r4=7; c->r5=c->r19; c->r6=extend(retrace);
        f.call(registerEvent);
        c->r4=3; c->r5=c->r19; c->r6=c->r16;
        f.call(registerEvent);
        c->r4=0;
        f.call(revision(0x80077910,0x80077960));
        c->r3=c->r2;
        c->r2=int32_t(c->r3)<int32_t(c->r17);
        if (c->r2) {
            c->r18=c->r3;
            c->r4=0; c->r5=c->r17;
            f.call(setPriority);
        }
        f.call(disableIrq);
        c->r16=extend(thread);
        c->r4=c->r16; c->r5=0; c->r6=extend(revision(0x80078370,0x800783c0));
        c->r7=c->r20;
        f.put32(viManager,1);
        c->r3=c->r19;
        f.put32(f.base+20,c->r17);
        c->r17=c->r2;
        f.put32(viManager+4,thread);
        f.put32(viManager+8,eventQueue); f.put32(viManager+12,eventQueue);
        f.put32(viManager+16,0); f.put32(viManager+20,0); f.put32(viManager+24,0);
        f.put32(f.base+16,eventQueue);
        f.call(revision(0x80077840,0x80077890));
        f.call(revision(0x8007dce0,0x8007dd40));
        c->r4=c->r16;
        f.call(revision(0x80077a00,0x80077a50));
        c->r4=c->r17;
        f.call(restoreIrq);
        c->r2=extend(~0u);
        c->r4=0;
        if (c->r18!=c->r2) {
            c->r5=c->r18;
            f.call(setPriority);
        }
    }
    restore(f);
}

void video_manager_loop(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,48,__func__);
    save(f);
    c->r16=c->r4;
    f.put32(f.base+16,0);
    f.call(getContext);
    c->r2=f.u16(c->r2+2);
    f.put16(eventDelay,c->r2);
    c->r17=0;
    if (!c->r2) { c->r2=1; f.put16(eventDelay,1); }
    c->r18=c->r16; c->r20=videoEvent; c->r19=timerEvent;
    for (;;) {
        c->r4=extend(f.u32(c->r18+12)); c->r5=extend(f.base+16); c->r6=1;
        f.call(revision(0x800766d0,0x80076720));
        c->r2=f.u16(f.u32(f.base+16));
        if (c->r2==timerEvent) {
            f.call(revision(0x80077dc4,0x80077e14));
            continue;
        }
        if (c->r2!=videoEvent) continue;
        f.call(swapBuffers);
        c->r2=uint16_t(f.u16(eventDelay)-1);
        f.put16(eventDelay,c->r2);
        if (!c->r2) {
            f.call(getContext);
            c->r16=c->r2;
            c->r4=extend(f.u32(c->r16+16));
            if (c->r4) {
                c->r5=extend(f.u32(c->r16+20)); c->r6=0;
                f.call(revision(0x80076800,0x80076850));
            }
            c->r2=f.u16(c->r16+2);
            f.put16(eventDelay,c->r2);
        }
        c->r2=extend(f.u32(retraces)+1);
        f.put32(retraces,c->r2);
        if (c->r17) {
            c->r17=0;
            f.call(readCount);
            c->r16=c->r3=c->r2;
            c->r2=0;
            f.putPair(timeBase,Word(c->r3));
        }
        c->r16=extend(f.u32(lastRetrace));
        f.call(readCount);
        f.put32(lastRetrace,c->r2);
        c->r16=extend(c->r2-c->r16);
        const auto now=f.pair(timeBase)+Word(c->r16);
        c->r4=0; c->r5=c->r16; c->r6=Word(now)<Word(c->r5);
        c->r2=extend(now>>32); c->r3=extend(now);
        f.putPair(timeBase,now);
    }
}

void swap_video_context(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,40,__func__);
    f.push(5);
    const Word pending=f.u32(viCurrent+4);
    c->r16=extend(pending);
    const Word parity=f.u32(viBase+16)&1;
    c->r4=extend(f.u32(pending+4));
    const Word mode=f.u32(pending+8), field=mode+parity*20;
    c->r18=extend(mode); c->r17=parity;
    f.call(physical);
    c->r4=extend(f.u32(field+40));
    const bool scaleX=f.u16(pending)&2;
    c->r6=extend(c->r2+c->r4);
    const auto horizontal=f.u32(mode+32);
    if (scaleX) {
        f.put32(pending+32,(horizontal&~4095u)|f.u32(pending+32));
        c->r4=extend(~4095u);
    } else f.put32(pending+32,horizontal);
    if (f.u16(pending)&4) {
        const auto scale=f.u32(field+44)&4095;
        const float product=f.f32(pending+36)*float(scale);
        constexpr float high=2147483648.0f;
        const bool wide=product>=high;
        c->f0.fl=wide?product-high:high;
        if (!wide) c->f0.u32l=TRUNC_W_S(product);
        c->r4=wide ? extend(Word(TRUNC_W_S(c->f0.fl))|0x80000000u) : extend(c->f0.u32l);
        f.put32(pending+44,c->r4);
        c->r2=extend((f.u32(field+44)&~4095u)|Word(c->r4));
    } else {
        c->r2=extend(f.u32(field+44));
    }
    f.put32(pending+44,c->r2);
    const auto hStart=f.u32(mode+28);
    c->r17=extend(field);
    const auto flags=f.u16(pending);
    const auto offset=f.u32(viManager+28);
    c->r5=extend(offset);
    c->r3=extend(f.u32(field+48)-(offset<<16));
    c->r19=(flags&32)?0:extend(hStart);
    c->r20=extend(c->r3+offset);
    if (flags&64) {
        c->r4=extend(f.u32(pending+4));
        f.put32(pending+44,0);
        f.call(physical);
        c->r6=c->r2;
    }
    if (f.u16(pending)&128) {
        const Word scan=f.u16(pending+40);
        c->r4=extend(f.u32(pending+4));
        c->r2=extend((scan&1023)<<16);
        c->r3=0x03ff0000;
        f.put32(pending+44,c->r2);
        f.call(physical);
        c->r6=c->r2;
    }
    // The VI status word is committed last, after all per-field registers.
    f.put32(viBase+4,c->r6);
    f.put32(viBase+8,f.u32(mode+8));
    f.put32(viBase+20,f.u32(mode+12));
    f.put32(viBase+24,f.u32(mode+16));
    f.put32(viBase+28,f.u32(mode+20));
    f.put32(viBase+32,f.u32(mode+24));
    f.put32(viBase+36,c->r19);
    f.put32(viBase+40,c->r20);
    f.put32(viBase+44,f.u32(field+52));
    f.put32(viBase+12,f.u32(field+56));
    f.put32(viBase+48,f.u32(pending+32));
    f.put32(viBase+52,f.u32(pending+44));
    const auto status=f.u32(pending+12);
    const auto previous=f.u32(viCurrent);
    f.put32(viCurrent,pending); f.put32(viCurrent+4,previous);
    f.put32(viBase,status);
    for (Word i=0;i<48;i+=16) {
        c->r2=extend(f.u32(pending+i)); c->r3=extend(f.u32(pending+i+4));
        c->r4=extend(f.u32(pending+i+8)); c->r5=extend(f.u32(pending+i+12));
        f.put32(previous+i,c->r2); f.put32(previous+i+4,c->r3);
        f.put32(previous+i+8,c->r4); f.put32(previous+i+12,c->r5);
    }
    c->r6=extend(pending+48); c->r7=extend(previous+48);
    f.pop(5);
}
} // namespace recovered
