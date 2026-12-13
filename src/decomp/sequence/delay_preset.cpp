#include "score.hpp"

namespace recovered {
using namespace score;
namespace {
constexpr Word driverSlot=revision(0x80090604,0x80090664);
constexpr Word effectEngine=revision(0x800c0b48,0x800c0ba8);
constexpr Word delayLines=effectEngine+16, samples=effectEngine+20;
constexpr Word modulation=effectEngine+24, lowPass=effectEngine+32;

void allocate_array(Frame& f,Word heap,Word count,Word bytes) {
    auto& c=f.cpu;
    c.r4=c.r5=0; c.r6=extend(heap); c.r7=extend(count); c.r2=bytes;
    f.put32(f.frame+16,bytes);
    f.call(revision(0x80075340,0x80075390));
}
}
void initialize_mixer_channels(uint8_t* ram,recomp_context* c) {
    const Word config=c->r4;
    c->r3=extend(Memory{ram,__func__}.u32(driverSlot));
    const Word driver=c->r3;
    Frame f(ram,c,__func__,64,4,40);
    c->r18=c->r4;
    const auto heap=f.u32(config+20);
    c->r19=extend(heap);
    f.put32(driver,0);
    const auto voices=f.u32(config+4);
    f.put32(driver+32,0); f.put32(driver+28,0); f.put32(driver+56,voices);
    const auto rate=f.u32(config+24);
    f.put32(driver+68,184); f.put32(driver+64,rate);
    const auto dma=f.u32(config+16);
    f.put32(driver+76,1); f.put32(driver+72,0); f.put32(driver+36,dma);

    allocate_array(f,heap,1,68);
    c->r3=extend(f.u32(driverSlot));
    f.put32(c->r3+52,c->r2);
    f.put32(c->r2+20,0);
    c->r3=extend(f.u32(c->r3+52));
    f.put32(c->r3+24,f.u32(config+4));
    allocate_array(f,heap,f.u32(config+4),4);
    c->r3=extend(f.u32(f.u32(driverSlot)+52));
    f.put32(c->r3+28,c->r2);
    allocate_array(f,heap,1,20);
    c->r3=extend(f.u32(driverSlot));
    c->r4=c->r2;
    f.put32(c->r3+48,c->r4);
    c->r2=f.u8(config+28); c->r5=c->r18;
    if (c->r2) {
        c->r4=0; c->r6=c->r19;
        f.call(revision(0x8006d328,0x8006d378));
        c->r4=extend(f.u32(driverSlot));
        f.put32(f.u32(c->r4+52)+32,c->r2);
        c->r3=extend(f.u32(c->r4+48));
        f.put32(c->r3+4,revision(0x8006fc70,0x8006fcc0));
    } else f.put32(c->r4+4,revision(0x8006e3e0,0x8006e430));
    const auto owner=f.u32(driverSlot);
    for (Word offset:{4,8,20,24,12,16}) f.put32(owner+offset,0);

    allocate_array(f,heap,f.u32(config+4),140);
    c->r3=extend(f.u32(config+4)); c->r16=0;
    if (int32_t(c->r3)>0) {
        c->r17=c->r2;
        do {
            c->r5=extend(f.u32(driverSlot)+4); c->r4=c->r17;
            f.call(revision(0x800752ac,0x800752fc));
            c->r2=extend(f.u32(driverSlot));
            f.put32(c->r17+8,0);
            c->r5=extend(f.u32(c->r2+36)); c->r4=c->r17; c->r6=c->r19;
            f.call(revision(0x8006e86c,0x8006e8bc));
            c->r2=extend(f.u32(driverSlot));
            c->r4=extend(f.u32(c->r2+52));
            const auto index=f.u32(c->r4+20);
            c->r5=extend(f.u32(c->r4+28));
            c->r3=extend(c->r5+index*4);
            f.put32(c->r4+20,index+1);
            f.put32(c->r3,c->r17);
            const auto count=f.s32(config+4);
            ++c->r16;
            c->r2=int32_t(c->r16)<count;
            c->r17=extend(c->r17+140);
        } while (c->r2);
    }
    allocate_array(f,heap,f.u32(config+8),28);
    c->r4=extend(f.u32(driverSlot));
    f.put32(c->r4+44,0);
    c->r3=extend(f.u32(config+8)); c->r16=0;
    if (int32_t(c->r3)>0) {
        c->r3=c->r2;
        do {
            f.put32(c->r3,f.u32(c->r4+44));
            f.put32(c->r4+44,c->r3);
            const int count=f.s32(config+8);
            ++c->r16;
            c->r2=int32_t(c->r16)<count;
            c->r3=extend(c->r3+28);
        } while(c->r2);
    }
    c->r2=extend(f.u32(driverSlot)); f.put32(c->r2+40,heap);
    f.finish();
}
void allocate_effect_state(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,40,3,24);
    c->r17=c->r4; c->r18=c->r5; c->r16=c->r6;
    const Word heap=c->r6;
    allocate_array(f,heap,1,44);
    c->r3=extend(revision(0x80074968,0x800749b8));
    f.put32(c->r17,c->r2); f.put32(c->r2+40,c->r3);
    f.call(revision(0x8006d7b8,0x8006d808));
    allocate_array(f,heap,c->r2,40); f.put32(delayLines,c->r2);
    f.call(revision(0x8006d7fc,0x8006d84c));
    allocate_array(f,heap,c->r2,2); f.put32(samples,c->r2);
    Word target=modulation;
    for (Word bytes:{52,32,48,8}) {
        allocate_array(f,heap,1,bytes);
        f.put32(target,c->r2);
        target+=4;
    }
    c->r4=extend(f.u32(c->r18+32));
    f.call(revision(0x8006d4c0,0x8006d510));
    f.finish();
}
void load_delay_preset(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto driver=m.u32(effectEngine);
    Frame f(ram,c,__func__,48,6);
    const Word preset=c->r4;
    c->r17=c->r4;
    const Word fx=f.u32(f.u32(driver+52)+36);
    c->r19=extend(fx);
    f.put8(fx+36,f.u32(preset)); f.put32(fx+28,f.u32(preset+4));
    const auto lines=f.u32(delayLines);
    c->r3=extend(f.u32(fx+28));
    f.put32(fx+32,lines);
    const auto buffer=f.u32(samples);
    f.put32(fx+20,buffer); f.put32(fx+24,buffer);
    for (uint16_t i=0;i<Word(c->r3);i++) {
        f.put16(f.u32(fx+20)+i*2,0);
        c->r3=extend(f.u32(fx+28));
    }
    c->r2=f.u8(fx+36); c->r18=0; c->r16=2;
    if (c->r2) {
        c->r20=extend(modulation); c->r21=extend(lowPass);
        do {
            const Word line=f.u32(fx+32)+40*uint16_t(c->r18);
            const Word values=preset+4*uint16_t(c->r16);
            c->r4=c->r16; c->r6=c->r4+1; c->r5=extend(line);
            f.put32(line,f.u32(values)); f.put32(line+4,f.u32(values+4));
            f.put16(line+10,f.u32(values+8));
            f.put16(line+8,f.u32(values+12)); f.put16(line+12,f.u32(values+16));
            if (f.u32(values+20)) {
                const double rate=float(f.s32(values+20))/1000.f;
                const int hz=f.s32(f.u32(effectEngine)+64);
                const auto end=f.u32(line+4);
                const Word distance=end-f.u32(line);
                f.putf(line+16,float((rate+rate)/hz));
                const auto divisor=constant(f,revision(0x80094010,0x80094070));
                const auto scale=double(float(f.s32(values+24)))/divisor;
                double duration=int32_t(distance);
                if (duration<0) duration+=constant(f,revision(0x80094018,0x80094078));
                c->f0.d=scale*duration; c->f0.fl=float(c->f0.d);
                f.put32(line+24,0); f.putf(line+20,1); f.putf(line+28,c->f0.fl);
                const auto mod=f.u32(modulation);
                f.put32(line+36,mod);
                f.put32(mod+20,f.u32(modulation+4));
                f.put32(f.u32(line+36)+32,0);
                f.put32(f.u32(line+36)+36,1);
            } else f.put32(line+36,0);
            c->r16+=8;
            if (f.u32(values+28)) {
                const auto filter=f.u32(lowPass);
                f.put32(line+32,filter);
                f.put32(filter+40,f.u32(lowPass+4));
                c->r3=extend(f.u32(line+32));
                c->r2=extend(f.u32(values+28));
                f.put16(c->r3,c->r2);
                c->r4=extend(f.u32(line+32));
                f.call(revision(0x800720a0,0x800720f0));
            } else f.put32(line+32,0);
            c->r3=f.u8(fx+36);
            c->r2=uint16_t(++c->r18);
        } while (c->r2<c->r3);
    }
    f.finish();
}
} // namespace recovered
