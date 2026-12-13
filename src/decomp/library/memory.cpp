#include "bridge.hpp"
namespace recovered {
void clear_bytes(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    uint32_t dst=c->r4;
    int32_t remaining=c->r5;
    const auto prefix=(-dst)&3;
    c->r3=remaining<12 ? extend(-dst) : prefix;
    if (remaining>=12) {
        if (prefix) {
            do_swl(ram,0,extend(dst),0);
            remaining-=prefix;
            dst+=prefix;
        }
        // The original unrolls each group of eight writes. Issuing a checked
        // store for each word preserves the host event cadence.
        while (remaining>=4) {
            m.put32(dst,0);
            dst+=4;
            remaining-=4;
        }
    }
    while (remaining>0) {
        m.put8(dst++,0);
        --remaining;
    }
    c->r4=extend(dst);
    c->r5=extend(dst+remaining);
}

void format_to_string(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t dst=c->r4, format=c->r5, frame=uint32_t(c->r29)-24;
    m.put32(frame+28,format);
    m.put32(frame+32,c->r6);
    m.put32(frame+36,c->r7);
    c->r29=extend(frame);
    m.put32(frame+16,c->r16);
    m.put32(frame+20,c->r31);
    c->r16=extend(dst);
    c->r4=extend(revision(0x80076528,0x80076578));
    c->r5=extend(dst);
    c->r6=extend(format);
    c->r7=extend(frame+32);
    invoke(revision(0x8007cd60,0x8007cdc0),ram,c);
    const int32_t written=c->r2;
    if (written>=0) m.put8(dst+written,0);
    c->r2=c->r3=extend(written);
    c->r31=extend(m.u32(frame+20));
    c->r16=extend(m.u32(frame+16));
    c->r29=extend(frame+24);
}
} // namespace recovered
