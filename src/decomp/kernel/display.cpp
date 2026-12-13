#include "kernel.hpp"

namespace recovered {
using namespace kernel;
void set_video_blackout(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,24,__func__);
    f.push(1);
    c->r16=c->r4;
    f.call(disableIrq);
    c->r16&=255;
    c->r4=c->r2;
    c->r3=extend(f.u32(viCurrent+4));
    const auto old=f.u16(c->r3);
    c->r2=c->r16 ? old|32 : old&~32;
    f.put16(c->r3,c->r2);
    f.call(restoreIrq);
    f.pop(1);
}
void pack_fixed_matrix(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->f0.fl=65536.f;
    // The RSP stores four rows of integer halves, followed by the fractions.
    for (Word pair=0;pair<8;pair++) {
        const auto left=Word(TRUNC_W_S(m.f32(c->r4)*65536.f));
        const auto right=Word(TRUNC_W_S(m.f32(c->r4+4)*65536.f));
        m.put32(c->r5,(left&0xffff0000u)|(right>>16));
        m.put32(c->r5+32,(left<<16)|(right&65535));
        c->r5=extend(c->r5+4);
        c->r4=extend(c->r4+8);
    }
}
} // namespace recovered
