#include "mixer.hpp"

namespace recovered {
using namespace mixer;
namespace {
constexpr auto gains=revision(0x800904f0,0x80090550);
constexpr auto rampTable=revision(0x80094098,0x800940f8);
constexpr auto allocate=revision(0x80075340,0x80075390);
double load_constant(uint8_t* ram,Word at) {
    return std::bit_cast<double>(load_doubleword(ram,extend(at),0));
}
void write_ramp(Call& f,bool right) {
    auto& c=f.cpu;
    const Word voice=c.r17;
    const int pan=f.s16(voice+88);
    const int volume=f.s16(voice+90);
    if (!right) f.put32(voice+120,0);
    const int coefficient=f.s16(gains+(right?127-pan:pan)*2);
    c.r3=extend((volume*coefficient)>>15);
    c.f12.d=f.s16(voice+(right?94:92));
    c.r4=extend(f.u32(voice+116));
    c.f14.d=int16_t(c.r3);
    const Word output=voice+(right?106:100);
    c.r2=extend(output);
    f.put16(output+4,c.r3);
    f.put32(f.base+16,c.r4); f.put32(f.base+20,output);
    f.call(revision(0x8006f1dc,0x8006f22c));
    f.put16(output+2,c.r2);
}
}
void compute_gain_step(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto samples=m.s32(c->r29+16);
    c->r5=extend(m.u32(c->r29+20));
    if (samples==0) {
        const bool rising=c->f12.d<=c->f14.d;
        m.put16(c->r5,rising?65535:0);
        c->r2=extend(rising?32767:-32768);
        return;
    }
    const double floor=load_constant(ram,rampTable);
    const auto perSample=floor/double(samples);
    if (c->f14.d<floor) c->f14.d=floor;
    if (c->f12.d<=0.) c->f12.d=floor;
    // Keep the integer part and the fractional output separate. This
    // adjusts a negative step toward the floor for the unsigned fraction.
    const auto step=(c->f14.d-c->f12.d)*perSample*load_constant(ram,rampTable+8);
    const int32_t whole=TRUNC_W_D(step);
    const double adjusted=(step-int16_t(whole))+floor;
    const int32_t carry=TRUNC_W_D(adjusted);
    const double fraction=(adjusted-int16_t(carry))*load_constant(ram,rampTable+16);
    c->f0.d=load_constant(ram,rampTable+24);
    c->r3=extend(Word(whole)-1+Word(carry));
    if (fraction>=c->f0.d) {
        c->f0.d=fraction-c->f0.d;
        c->r4=extend(Word(TRUNC_W_D(c->f0.d))|0x80000000);
    } else {
        c->f0.u32l=TRUNC_W_D(fraction);
        c->r4=extend(c->f0.u32l);
    }
    m.put16(c->r5,c->r4);
    c->r2=extend(int16_t(c->r3));
}

void mix_voice_envelope(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,56,4,32);
    const Word voice=c->r4;
    c->r17=c->r4; c->r19=c->r5;
    const auto playing=f.u32(voice+132);
    c->r18=extend(f.u32(f.base+72));
    c->r7=c->r7==0;
    if (playing!=1||c->r7) {
        c->r2=c->r18;
        f.finish();
        return;
    }
    c->r2=0; c->r6=c->r18;
    f.call(revision(0x8006fa90,0x8006fae0));
    c->r3=extend(f.u32(voice+120));
    c->r18=c->r2;
    if (c->r3) {
        write_ramp(f,false);
        write_ramp(f,true);
        auto emit=[&](Word command,Word level,Word high,Word low) {
            f.put32(c->r18,command|f.u16(voice+level));
            const Word top=f.u16(voice+high);
            c->r3=f.u16(voice+low);
            f.put32(c->r18+4,(top<<16)|c->r3);
            c->r18=extend(c->r18+8);
        };
        emit(0x09000000,104,102,100);
        emit(0x09060000,92,96,98);
        emit(0x09040000,110,108,106);
        c->r3=0x03010000;
        c->r2=c->r3|f.u16(voice+94);
    } else c->r2=0x03000000;
    c->r16=c->r18;
    f.put32(c->r16,c->r2);
    c->r4=extend(f.u32(voice+84));
    c->r18=extend(c->r18+8);
    f.call(revision(0x80076190,0x800761e0));
    f.put32(c->r16+4,c->r2);
    f.put16(c->r19,f.u16(c->r19)+368);
    c->r3=extend(f.u32(voice+112)+184);
    f.put32(voice+112,c->r3);
    c->r2=c->r18;
    f.finish();
}

void create_delay_effect(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,56,7,24);
    const Word config=c->r5;
    c->r16=c->r4; c->r22=c->r5; c->r21=c->r6;
    auto new_block=[&](Word count,Word size) {
        c->r4=c->r5=0; c->r6=c->r21; c->r7=extend(count);
        c->r2=size; f.put32(f.base+16,size);
        f.call(allocate);
        return Word(c->r2);
    };
    const Word effect=new_block(1,44);
    c->r19=extend(effect);
    f.put32(c->r16,effect);
    constexpr Word firstPreset=revision(0x80090360,0x800903c0);
    constexpr Word offsets[]={360,0,104,280,320,240};
    const Word type=f.u8(config+28);
    const Word spec=type==6?f.u32(config+32):firstPreset+offsets[type>5?0:type];
    c->r18=extend(spec);
    c->r3=extend(type-1);
    f.put8(effect+36,f.u32(spec)); const auto count=f.u8(effect+36);
    f.put32(effect+28,f.u32(spec+4));
    f.put32(effect+32,new_block(count,40));
    const auto data=new_block(f.u32(effect+28),2);
    c->r3=extend(f.u32(effect+28));
    c->r17=2; c->r4=0;
    f.put32(effect+20,data); f.put32(effect+24,data);
    while (uint16_t(c->r4)<Word(c->r3)) {
        f.put16(f.u32(effect+20)+2*uint16_t(c->r4),0);
        c->r3=extend(f.u32(effect+28));
        ++c->r4;
    }
    c->r2=f.u8(effect+36); c->r20=0;
    if (c->r2) do {
        const Word line=f.u32(effect+32)+uint16_t(c->r20)*40;
        c->r16=extend(line);
        const Word record=spec+4*uint16_t(c->r17);
        f.put32(line,f.u32(record));
        f.put32(line+4,f.u32(record+4));
        f.put16(line+10,f.u32(record+8)); f.put16(line+8,f.u32(record+12));
        f.put16(line+12,f.u32(record+16));
        if (f.u32(record+20)) {
            const double rate=float(f.s32(record+20))/1000.f;
            c->f0.d=(rate+rate)/f.s32(config+24);
            const Word end=f.u32(line+4);
            const Word first=f.u32(line), distance=end-first;
            const double scale=load_constant(ram,revision(0x80094038,0x80094098));
            f.putf(line+16,float(c->f0.d));
            const auto depth=double(float(f.s32(record+24)))/scale;
            double length=int32_t(distance);
            if (length<0) length+=load_constant(ram,revision(0x80094040,0x800940a0));
            c->f0.d=depth*length;
            c->f0.fl=float(c->f0.d);
            f.put32(line+24,0); f.putf(line+20,1); f.putf(line+28,c->f0.fl);
            c->r3=extend(first);
            f.put32(line+36,new_block(1,52));
            const auto state=new_block(1,32);
            c->r3=extend(f.u32(line+36));
            f.put32(c->r3+20,state);
            f.put32(f.u32(line+36)+32,0);
            c->r3=extend(f.u32(line+36));
            f.put32(c->r3+36,1);
        } else f.put32(line+36,0);
        c->r17+=8;
        c->r4=0;
        if (f.u32(record+28)) {
            f.put32(line+32,new_block(1,48));
            const auto state=new_block(1,8);
            f.put32(f.u32(line+32)+40,state);
            c->r3=extend(f.u32(line+32));
            c->r2=extend(f.u32(record+28));
            f.put16(c->r3,c->r2);
            c->r4=extend(f.u32(line+32));
            f.call(revision(0x800720a0,0x800720f0));
        } else f.put32(line+32,0);
        c->r3=f.u8(effect+36);
        c->r2=uint16_t(++c->r20);
    } while (c->r2<c->r3);
    f.finish();
}
} // namespace recovered
