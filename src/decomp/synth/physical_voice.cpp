#include "mixer.hpp"
#include <initializer_list>
namespace recovered {
using namespace mixer;
namespace {
constexpr Word updateDecoder=revision(0x8006f7b8,0x8006f808);
constexpr Word decode=revision(0x8006f370,0x8006f3c0);
}
void initialize_physical_voice(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,48,4,24);
    const Word voice=c->r4;
    c->r16=c->r4; c->r17=c->r5; c->r19=c->r6; c->r18=32;
    auto state=[&](Word bytes) {
        c->r4=c->r5=0; c->r6=c->r19; c->r7=1;
        f.put32(f.base+16,bytes);
        f.call(revision(0x80075340,0x80075390));
        return Word(c->r2);
    };
    f.put32(voice+12,state(32)); f.put32(voice+16,state(32));
    c->r4=extend(voice+44);
    f.call(c->r17);
    c->r17=1;
    f.put32(voice+40,c->r2);
    f.put32(voice+52,0); f.put32(voice+56,1); f.put32(voice+60,0);
    f.put32(voice+64,state(32));
    c->f0.fl=1;
    f.put32(voice+76,0); f.put32(voice+80,1); f.put32(voice+72,0);
    f.putf(voice+68,c->f0.fl);
    c->r2=80;
    f.put32(voice+84,state(80));
    c->r2=1;
    f.put32(voice+120,1); f.put32(voice+132,0);
    for (Word i:{90,104,110,92,94}) f.put16(voice+i,1);
    f.put16(voice+96,0); f.put16(voice+98,0);
    for (int i=0;i<2;++i) { f.put16(voice+102,1); f.put16(voice+100,0); }
    f.put32(voice+112,0); f.put32(voice+116,0); f.put16(voice+88,0);
    f.put32(voice+124,0); f.put32(voice+128,0);
    f.finish();
}
void control_physical_voice(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,0);
    const Word voice=c->r4;
    switch (Word(c->r5)) {
    case 3:
        if (const auto last=f.u32(voice+128)) f.put32(last,c->r6);
        else f.put32(voice+124,c->r6);
        f.put32(voice+128,c->r6);
        break;
    case 9:
        f.put32(voice+132,1);
        break;
    case 4:
        c->r3=1;
        f.put32(voice+120,1); f.put32(voice+132,0); f.put16(voice+90,1);
        f.put32(voice+116,0); f.put32(voice+76,0); f.put32(voice+80,1); f.put32(voice+72,0);
        [[fallthrough]];
    default:
        f.call(updateDecoder);
        break;
    }
    c->r2=0;
    f.finish();
}
void step_voice_gain(uint8_t*,recomp_context* c) {
    const Word blocks=Word(int32_t(c->r5)>>3);
    c->r5=extend(blocks);
    c->r3=extend(c->r6<<16);
    Word gain=c->r4;
    if (blocks) {
        const Word fraction=Word(c->r7&65535)*blocks;
        c->r3=extend(Word(int16_t(c->r6))*blocks);
        gain+=Word(c->r3)+Word(int32_t(fraction)>>16);
    }
    c->r2=extend(int16_t(gain));
}
void configure_voice_decoder(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,0);
    const Word voice=c->r4;
    c->r7=c->r4; c->r2=4;
    if (c->r5==4) {
        const auto wave=f.u32(voice+32);
        c->r2=extend(wave); c->r4=1;
        f.put32(voice+52,0); f.put32(voice+56,1); f.put32(voice+48,0);
        if (wave) {
            const auto start=f.u32(wave);
            c->r3=extend(f.u32(voice+32));
            f.put32(voice+60,start);
            c->r2=f.u8(c->r3+8);
            if (c->r2<2) {
                c->r2=extend(f.u32(c->r3+12));
                if (c->r2) {
                    c->r2=extend(f.u32(c->r2+8));
                    f.put32(voice+28,c->r2);
                }
            }
        }
    } else if (c->r5==5) {
        f.put32(voice+32,c->r6);
        const auto base=f.u32(c->r6);
        c->r4=extend(f.u32(voice+32));
        f.put32(voice+48,0); f.put32(voice+60,base);
        const auto type=f.u8(c->r4+8);
        c->r3=type; c->r2=1;
        if (type<2) {
            Word wave=c->r4;
            if (type==0) {
                // ADPCM occupies nine bytes per sixteen source samples.
                f.put32(wave+4,(f.s32(wave+4)/9)*9);
                const auto book=f.u32(f.u32(voice+32)+16);
                const auto predictors=f.u32(book+4);
                c->r3=extend(f.u32(book)*predictors*16);
                wave=f.u32(voice+32);
                f.put32(voice+36,c->r3);
                c->r6=32;
            }
            const auto loop=f.u32(wave+12);
            c->r2=extend(loop);
            if (!loop) {
                f.put32(voice+28,0); f.put32(voice+24,0); f.put32(voice+20,0);
            } else {
                for (int i=0;i<2;i++) {
                    const auto point=f.u32(c->r2+4*i);
                    c->r3=extend(f.u32(voice+32));
                    f.put32(voice+20+4*i,point);
                    c->r2=extend(f.u32(c->r3+12));
                }
                if (!type) c->r3=extend(f.u32(voice+32));
                c->r2=extend(f.u32(c->r2+8));
                f.put32(voice+28,c->r2);
                if (!type) {
                    c->r4=extend(f.u32(c->r3+12)+12);
                    c->r5=extend(f.u32(voice+16));
                    f.call(revision(0x80075390,0x800753e0));
                }
            }
        }
    } else c->r2=5;
    f.finish();
}
void emit_adpcm_commands(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,48,7);
    const Word voice=c->r5;
    c->r19=extend(f.u32(f.base+68)); c->r22=extend(f.u32(f.base+72));
    c->r21=f.u16(f.base+66);
    c->r17=c->r4; c->r18=c->r5; c->r20=c->r6; c->r16=c->r7;
    Word skip=0;
    if (int32_t(c->r16)>0) {
        c->r2=extend(f.u32(voice+40)); c->r4=extend(f.u32(voice+60));
        c->r6=extend(f.u32(voice+44)); c->r5=c->r16;
        f.call(c->r2);
        skip=c->r2&7;
        const Word length=(Word(c->r16)+skip+8)&0xff8;
        f.put32(c->r17,0x04000000|(length<<12)|(c->r19&4095));
        f.put32(c->r17+4,c->r2-skip);
        c->r17=extend(c->r17+8);
    }
    if (c->r22&2) {
        f.put32(c->r17,0x0f000000); f.put32(c->r17+4,f.u32(voice+16)&0x1fffffff);
        c->r17=extend(c->r17+8);
    }
    c->r7=0xffffff; c->r2=extend(c->r17+8); c->r6=c->r17;
    const auto state=f.u32(voice+12);
    const Word packed=(Word(c->r22)<<28)|((Word(c->r20)*2&4095)<<16)|(skip<<12)|(c->r21&4095);
    c->r4=extend(packed);
    c->r3=0x01000000; c->r5=c->r3|(state&0xffffff);
    f.put32(c->r6+4,packed); f.put32(c->r6,c->r5);
    f.put32(voice+56,0);
    f.finish();
}
void resample_voice_block(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,48,3,24);
    const Word voice=c->r4;
    c->r17=c->r4; c->r16=c->r5; c->r18=c->r6;
    scooby_memory_write(ram,extend(f.base+40),8,c->f20.u64,__func__);
    c->r3=extend(f.u32(voice+72));
    c->r2=368;
    f.put16(f.base+16,368);
    if (c->r3) {
        c->r5=extend(f.base+16); c->r6=184; c->r7=c->r18;
        f.call(decode);
        c->r18=c->r4=c->r2;
        c->r3=0x0a000000;
        f.put32(c->r4,c->r3|(Word(f.s16(f.base+16))&0xffffff));
        const Word addr=f.u16(c->r16);
        f.put32(c->r4+4,(addr<<16)|368);
    } else {
        c->f0.d=f.f32(voice+68);
        const auto limit=std::bit_cast<double>(load_doubleword(ram,extend(revision(0x800940c0,0x80094120)),0));
        if (limit<c->f0.d) f.put32(voice+68,0x3ffffeb0);
        const float rate=f.f32(voice+68);
        c->f20.fl=32768.f;
        c->r2=extend(TRUNC_W_S(rate*32768.f));
        const float fixed=float(int32_t(c->r2))/32768.f;
        const float count=f.f32(voice+76)+fixed*184.f;
        c->r6=extend(TRUNC_W_S(count));
        c->f0.fl=float(int32_t(c->r6));
        c->r4=c->r17; c->r5=extend(f.base+16); c->r7=c->r18;
        f.putf(voice+68,fixed); f.putf(voice+76,count-c->f0.fl);
        f.call(decode);
        c->f0.fl=f.f32(voice+68)*32768.f;
        c->r4=extend(f.u32(voice+64));
        c->r18=c->r2;
        c->r16=Word(TRUNC_W_S(c->f0.fl))&65535;
        f.call(revision(0x80076190,0x800761e0));
        c->r4=c->r18;
        f.put32(c->r4,0x05000000|(c->r2&0xffffff));
        const auto first=f.u32(voice+80);
        const auto input=f.u16(f.base+16);
        c->r3=(input&4095)<<2;
        f.put32(c->r4+4,(first<<30)|(c->r16<<14)|c->r3);
        f.put32(voice+80,0);
    }
    c->r2=extend(c->r18+8);
    f.finish();
    c->f20.u64=load_doubleword(ram,extend(f.base+40),0);
}
} // namespace recovered
