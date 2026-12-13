#include "mixer.hpp"

namespace recovered {
using namespace mixer;
void pull_aux_bus(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word synth=m.u32(driver);
    Call f(ram,c,__func__,48,4,24);
    c->r19=c->r4;
    c->r18=extend(f.u32(synth+52));
    c->r6=c->r3=c->r5;
    c->r4=extend(f.u32(c->r18+28));
    f.put32(c->r3,0x020007c0);
    f.put32(c->r3+4,0x2e0);
    c->r2=extend(f.u32(c->r18+20));
    c->r6=extend(c->r6+8);
    c->r16=0;
    if (int32_t(c->r2)>0) {
        c->r17=c->r4;
        do {
            c->r4=extend(f.u32(c->r17));
            c->r17=extend(c->r17+4);
            c->r5=c->r19;
            f.call(revision(0x8006e9a0,0x8006e9f0));
            const auto count=f.s32(c->r18+20);
            c->r16=extend(c->r16+1);
            c->r3=int32_t(c->r16)<count;
            c->r6=c->r2;
        } while(c->r3);
    }
    c->r2=c->r6;
    f.finish();
}
void create_bus_effect(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto synth=m.u32(driver);
    Call f(ram,c,__func__,24,1);
    const Word offset=Word(int16_t(c->r4))*4;
    c->r16=extend(offset);
    c->r2=extend(f.u32(synth+52));
    c->r4=extend(c->r2+offset+36);
    f.call(revision(0x8006e480,0x8006e4d0));
    c->r16=extend(f.u32(f.u32(driver)+52)+offset);
    c->r2=extend(f.u32(c->r16+36));
    f.finish();
}
void mix_output_channels(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,0);
    c->r3=extend(f.u32(driver));
    f.put32(c->r5,0x020004e0); f.put32(c->r5+4,0x2e0);
    c->r2=extend(f.u32(f.u32(c->r3+48)+4));
    c->r5=extend(c->r5+8);
    f.call(Word(c->r2));
    c->r5=c->r2;
    c->r3=extend(c->r5+8);
    c->r6=0x0c007fff;
    c->r4=0x07c004e0;
    c->r7=0x09300650;
    c->r2=extend(c->r3+8);
    f.put32(c->r5,c->r6); f.put32(c->r5+4,c->r4);
    f.put32(c->r3,c->r6); f.put32(c->r3+4,c->r7);
    f.finish();
}
void write_audio_buffer(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,0);
    f.call(revision(0x800712a0,0x800712f0));
    f.put32(c->r2,0x0d000000);
    const auto state=f.u32(driver);
    c->r3=extend(c->r2+8);
    f.put32(c->r3,0x062e0000);
    c->r4=extend(f.u32(state+72));
    c->r2=extend(c->r3+8);
    f.put32(c->r3+4,c->r4);
    f.finish();
}
} // namespace recovered
