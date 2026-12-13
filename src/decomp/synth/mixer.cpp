#include "mixer.hpp"

namespace recovered {
using namespace mixer;
void reset_mixer_heap(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,32,2);
    c->r16=c->r4; c->r17=c->r5;
    c->r5=0; c->r6=c->r17;
    f.call(revision(0x8006e210,0x8006e260));
    c->r4=extend(arena); c->r5=c->r16; c->r6=c->r17;
    f.call(revision(0x80075300,0x80075350));
    f.finish();
}
void allocate_mixer_bytes(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,32,0,24);
    f.put32(f.base+16,c->r4);
    c->r4=c->r5=0; c->r6=extend(arena); c->r7=1;
    f.call(revision(0x80075340,0x80075390));
    f.finish();
}
void mixer_heap_usage(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r3=extend(m.u32(arena+4));
    c->r2=extend(c->r3-m.u32(arena));
}
void mixer_heap(uint8_t*,recomp_context* c) { c->r2=extend(arena); }
void fill_mixer_bytes(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word size=c->r6;
    for (Word i=0;i<size;i++) m.put8(c->r4+i,c->r5);
    c->r2=extend(~0u);
    if (size) {
        c->r3=c->r2;
        c->r4=extend(c->r4+size);
    }
}
void move_mixer_bytes(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word dst=c->r4, src=c->r5, size=c->r6;
    c->r2=c->r6=extend(~0u);
    if (size) c->r3=c->r2;
    const bool backwards=src<dst;
    for (Word i=0;i<size;i++) {
        const auto offset=backwards?size-i-1:i;
        c->r2=m.u8(src+offset);
        m.put8(dst+offset,c->r2);
    }
    if (!backwards) {
        c->r4=extend(dst+size);
        c->r5=extend(src+size);
    }
}

// The mixer renders in blocks of 184 samples. Length is always rounded
// up to the next block, including when the quotient is already aligned.
void configure_audio_frames(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word divisor=c->r6;
    if (!divisor) { do_break(revision(0x8006e2d0,0x8006e320)); return; }
    const Word target=(Word(c->r4)*Word(c->r5)+divisor-1)/divisor;
    const Word normal=(target/184+1)*184;
    const Word product=normal*Word(c->r7);
    const Word reserve=product/100;
    m.put32(frameLengths,normal);
    m.put32(frameLengths+4,normal-184);
    m.put32(frameLengths+8,normal+184);
    m.put32(frameLengths+12,reserve);
    c->r4=extend(target); c->r7=extend(product);
    c->r3=extend(normal); c->r2=extend(normal+reserve+184);
}
void choose_audio_frame(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word reserve=m.u32(frameLengths+12);
    const bool high=reserve+184<Word(c->r4), low=Word(c->r4)<reserve;
    c->r3=extend(reserve);
    if (!high && !low) m.put32(adjustment,1);
    else if (m.u32(adjustment)) {
        c->r2=extend(m.u32(frameLengths+(high?4:8)));
        m.put32(adjustment,0);
        return;
    }
    c->r2=extend(m.u32(frameLengths));
}
void apply_voice_update(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,0);
    f.call(revision(0x8006f7b8,0x8006f808));
    c->r2=0;
    f.finish();
}
void start_audio_mixer(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(library));
    Call f(ram,c,__func__,24,0);
    if (!c->r2) {
        c->r2=extend(m.u32(driver));
        m.put32(library,c->r4);
        if (!c->r2) {
            m.put32(driver,c->r4);
            c->r4=c->r5;
            f.call(revision(0x80070ca0,0x80070cf0));
        }
    }
    f.finish();
}
void stop_audio_mixer(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(library));
    Call f(ram,c,__func__,24,0);
    if (c->r2) {
        f.call(revision(0x80070910,0x80070960));
        m.put32(library,0);
        m.put32(driver,0);
    }
    f.finish();
}
void attach_mixer_player(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,1);
    c->r16=c->r4; c->r4=1;
    constexpr auto changeMask=revision(0x80071320,0x80071370);
    f.call(changeMask);
    c->r5=extend(f.u32(driver));
    f.put32(c->r16+16,f.u32(c->r5+32));
    c->r3=extend(f.u32(c->r5));
    c->r4=c->r2;
    f.put32(c->r16,c->r3);
    f.put32(c->r5,c->r16);
    f.call(changeMask);
    f.finish();
}
void clear_mixer_players(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(driver));
    m.put32(c->r2,0);
}
void change_interrupt_mask(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word saved=cop0_status_read(c);
    const Word allowed=m.u32(interruptMask);
    Word previous=(saved&0xff01)|(~allowed&0xff00);
    constexpr Word miMask=0xa430000c;
    Word mi=m.u32(miMask);
    if (mi) mi|=(~(allowed>>16))&63;
    c->r2=extend(previous|(mi<<16));
    const Word requested=Word(c->r4)&allowed;
    const auto index=(requested>>16)&63;
    m.put32(miMask,m.u16(interruptTable+index*2));
    cop0_status_write(c,extend((saved&~0xff00u)|(requested&0xff00)));
}
} // namespace recovered
