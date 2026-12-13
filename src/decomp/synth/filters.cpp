#include "mixer.hpp"
#include <initializer_list>

namespace recovered {
using namespace mixer;
namespace {
constexpr Word makeFilter=revision(0x800741a0,0x800741f0);
constexpr Word allocate=revision(0x80075340,0x80075390);
constexpr Word physical=revision(0x80076190,0x800761e0);

double coefficient(Memory m,Word address) {
    return std::bit_cast<double>(load_doubleword(m.ram,extend(address),0));
}
void chain(Call& f,Word render,Word set,Word type) {
    auto& c=f.cpu;
    c.r5=extend(render); c.r6=extend(set); c.r7=type;
    f.call(makeFilter);
}
void allocate_state(Call& f,Word heap,Word bytes) {
    auto& c=f.cpu;
    c.r4=c.r5=0; c.r6=extend(heap); c.r7=1;
    f.put32(f.base+16,bytes);
    f.call(allocate);
}
void bus_filter(uint8_t* ram,recomp_context* c,bool main) {
    Call f(ram,c,__func__,32,3);
    c->r16=c->r4; c->r18=c->r5; c->r17=c->r6;
    if (main) chain(f,revision(0x800741c0,0x80074210),revision(0x80074300,0x80074350),7);
    else chain(f,revision(0x800733e0,0x80073430),revision(0x800734bc,0x8007350c),6);
    f.put32(c->r16+20,0);
    f.put32(c->r16+24,c->r17);
    f.put32(c->r16+28,c->r18);
    f.finish();
}
void append_source(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r7=extend(m.u32(c->r4+28));
    if (c->r5==2) {
        const auto index=m.u32(c->r4+20);
        c->r3=extend(index+1);
        m.put32(c->r4+20,c->r3);
        m.put32(c->r7+4*index,c->r6);
    }
    c->r2=0;
}
} // namespace
void initialize_signal_filter(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word filter=c->r4;
    m.put32(filter,0); m.put32(filter+4,c->r5); m.put32(filter+8,c->r6);
    m.put16(filter+12,0); m.put16(filter+14,0); m.put32(filter+16,c->r7);
}
void create_envelope_filter(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,40,2,24);
    const Word filter=c->r4;
    c->r16=c->r4; c->r17=c->r5;
    chain(f,revision(0x800734f0,0x80073540),revision(0x800739f0,0x80073a40),4);
    c->r2=80;
    allocate_state(f,c->r17,80);
    f.put32(filter+20,c->r2);
    c->r2=1;
    f.put32(filter+56,1);
    f.put32(filter+72,0);
    for (Word at : {26,40,46,28,30}) f.put16(filter+at,1);
    f.put16(filter+32,0); f.put16(filter+34,0);
    for (int channel=0;channel<2;++channel) {
        f.put16(filter+38,1); f.put16(filter+36,0);
    }
    f.put32(filter+48,0); f.put32(filter+52,0);
    f.put16(filter+24,0);
    for (Word at : {60,64,68}) f.put32(filter+at,0);
    f.finish();
}
void create_decoder_filter(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,48,4,24);
    const Word filter=c->r4;
    c->r16=c->r4; c->r19=c->r5; c->r18=c->r6;
    chain(f,revision(0x800728d0,0x80072920),revision(0x800730b0,0x80073100),0);
    c->r17=32;
    for (Word at : {20,24}) {
        allocate_state(f,c->r18,32);
        f.put32(filter+at,c->r2);
    }
    c->r4=extend(filter+52);
    f.call(c->r19);
    f.put32(filter+48,c->r2);
    c->r2=1;
    f.put32(filter+60,0); f.put32(filter+64,1); f.put32(filter+68,0);
    f.finish();
}
void create_resample_filter(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,40,2,24);
    const Word filter=c->r4;
    c->r16=c->r4; c->r17=c->r5;
    chain(f,revision(0x80074330,0x80074380),revision(0x8007451c,0x8007456c),1);
    c->r2=32;
    allocate_state(f,c->r17,32);
    c->f0.fl=1.0f;
    f.put32(filter+20,c->r2); c->r2=1;
    f.put32(filter+32,0); f.put32(filter+36,1);
    for (Word at : {48,28,40,44}) f.put32(filter+at,0);
    f.putf(filter+24,c->f0.fl);
    f.finish();
}
void create_aux_filter(uint8_t* ram,recomp_context* c) { bus_filter(ram,c,false); }
void create_main_filter(uint8_t* ram,recomp_context* c) { bus_filter(ram,c,true); }
void create_output_filter(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,1);
    c->r16=c->r4;
    chain(f,revision(0x80075180,0x800751d0),revision(0x80075228,0x80075278),3);
    c->r2=1;
    f.put32(c->r16+20,0); f.put32(c->r16+24,1);
    f.finish();
}
void connect_aux_source(uint8_t* ram,recomp_context* c) { append_source(ram,c); }
void connect_main_source(uint8_t* ram,recomp_context* c) { append_source(ram,c); }
void connect_effect_source(uint8_t* ram,recomp_context* c) {
    if (c->r5==1) Memory{ram,__func__}.put32(c->r4,c->r6);
    c->r2=0;
}

void build_low_pass_coefficients(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word filter=c->r4;
    const int half=m.s16(filter)>>1;
    c->r3=extend(half);
    m.put32(filter+44,1);
    m.put16(filter+2,0x4000-half);
    for (int j=7;j>=0;--j) m.put16(filter+8+j*2,0);
    const double unity=coefficient(m,revision(0x800941e0,0x80094240));
    const double rate=half/unity;
    double power=rate;
    m.put16(filter+24,half);
    for (int i=1;i<8;i++) {
        power*=rate;
        c->f0.d=power*unity;
        m.put16(filter+24+i*2,TRUNC_W_D(c->f0.d));
    }
    c->r5=16; c->r6=extend(filter+32); c->r7=c->r3; c->r2=0;
}
void scale_double_by_power(uint8_t*,recomp_context* c) {
    c->r2=extend(1u<<(c->r6&31));
    if (c->r6) c->f12.d*=double(int32_t(c->r2));
    c->f0.d=c->f12.d;
}
void apply_envelope_rate(uint8_t*,recomp_context* c) {
    c->r5=extend(int32_t(c->r5)>>3);
    c->r2=extend(Word(c->r6)<<16);
    if (!c->r5) { c->f0.fl=c->f12.fl; return; }
    float factor=(float(int32_t(c->r2))+float(c->r7&65535))/65536.f;
    float gain=1.f;
    c->r3=0;
    while (c->r3<32) {
        c->r2=c->r5&1;
        if (c->r2) gain*=factor;
        c->r5=extend(int32_t(c->r5)>>1);
        if (!c->r5) break;
        c->r3++;
        c->r2=c->r3<32;
        factor*=factor;
    }
    c->f0.fl=c->f12.fl*gain;
}
void advance_effect_phase(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    constexpr auto constants=revision(0x80094378,0x800943d8);
    const auto phase=Word(c->r4)+20;
    const auto step=m.f32(phase-4)*float(int32_t(c->r5));
    float value=m.f32(phase)+step;
    const auto threshold=coefficient(m,constants);
    m.putf(phase,value);
    if (threshold<value) value=float(double(value)-coefficient(m,constants+8));
    // Both stores are visible to the memory access counter, even if equal.
    m.putf(phase,value);
    const float amplitude=value<0?-value:value;
    c->f0.d=coefficient(m,constants+16);
    const float shifted=float(double(amplitude)-c->f0.d);
    c->f0.fl=m.f32(phase+8)*shifted;
}

void emit_pole_filter(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,32,2);
    const Word state=c->r4, out=c->r7;
    c->r17=c->r4; c->r16=c->r7;
    const Word input=c->r5&65535;
    c->r4=extend(state+8);
    c->r6=Word(c->r6*2)&65535;
    c->r5=extend((input<<16)|c->r6);
    c->r3=0x0b000020;
    f.put32(out,0x08000000|input); f.put32(out+4,c->r5);
    f.put32(out+8,c->r3);
    f.call(physical);
    f.put32(out+12,c->r2);
    const auto flags=f.u8(state+47);
    c->r3=0x0e000000|f.u16(state+2);
    f.put32(out+16,c->r3|(flags<<16));
    c->r4=extend(f.u32(state+40));
    f.call(physical);
    f.put32(out+20,c->r2);
    c->r2=extend(out+24);
    f.put32(state+44,0);
    f.finish();
}
void emit_output_commands(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,40,2,24);
    c->r17=c->r4; c->r16=c->r6;
    const auto fifth=f.u32(f.base+56);
    c->r4=extend(f.u32(c->r17));
    f.put32(f.base+16,fifth);
    c->r2=extend(f.u32(c->r4+4));
    f.call(c->r2);
    const Word out=c->r2;
    c->r5=extend(out); c->r6=extend(out+8); c->r7=extend(out+16);
    c->r3=extend(out+24);
    f.put32(out+4,(c->r16*2)&65535);
    f.put32(out,0x08000000); f.put32(out+8,0x0d000000);
    f.put32(out+12,0x04400580);
    f.put32(out+16,0x08000000); f.put32(out+20,(c->r16*4)&65535);
    f.put32(out+24,0x06000000);
    c->r4=extend(f.u32(c->r17+20));
    c->r2=extend(out+32);
    f.put32(out+28,c->r4);
    f.finish();
}
} // namespace recovered
