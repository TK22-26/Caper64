#include "score.hpp"

namespace recovered {
using namespace score;

// The two coefficient rows approximate opposite pitch changes. The decreasing
// branch takes the reciprocal after evaluating the polynomial. Retain the
// original mix of float powers and double coefficients.
void pitch_ratio(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const float shift=c->f12.fl;
    if (shift==0) { c->f0.fl=1; return; }
    const bool inverse=!(shift>0);
    const auto coeff=transposeTable+(inverse?0u:56u);
    const float x=inverse?-shift:shift;
    const float x2=x*x, x3=x2*x, x4=x2*x2, x5=x4*x, x6=x4*x2;
    const double linear=x*constant(m,coeff);
    const double square=x2*constant(m,coeff+8);
    const double cubic=x3*constant(m,coeff+16);
    const double quartic=x4*constant(m,coeff+24);
    const double one=constant(m,coeff+32);
    const double fifth=x5*constant(m,coeff+40);
    const double sixth=x6*constant(m,coeff+48);
    const double value=linear+one+square+cubic+quartic+fifth+sixth;
    c->f12.d=inverse?quartic:square;
    if (inverse) c->f14.d=square;
    c->f0.d=inverse?one/value:value;
    c->f0.fl=float(c->f0.d);
}

void random_track_variation(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    constexpr auto seed=globals+32;
    c->r7=0x48000000;
    for (int i=0;i<8;i++) {
        const auto old=m.u32(seed);
        const auto taps=old&0x48000000u;
        c->r3=taps==0x48000000 || taps==0x08000000;
        c->r5=extend(old<<1);
        m.put32(seed,c->r5);
        if (c->r3) m.put32(seed,c->r5|1);
    }
    c->r6=8;
    const float unit=float(m.s32(seed))/65536.f/65536.f;
    c->f0.fl=float(int32_t(c->r4))*unit;
    c->r2=extend(TRUNC_W_S(c->f0.fl));
}
void reset_track_state(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word t=c->r4;
    c->r6=c->r4;
    c->r7=m.u8(t+0xc9);
    m.put32(t+4,0);
    for (Word i=0;i<trackSize;i++) m.put8(t+i,0);
    c->r5=255;
    m.put8(t+0xcc,255); m.put8(t+0xbe,255);
    const auto tempo=m.s32(globals+16);
    if (!tempo) { do_break(revision(0x8006be54,0x8006bea4)); return; }
    c->r4=extend(0x6000/tempo);
    c->f0.u32l=0x42c7cccd;
    for (Word at : {0xd3,0xbc,0xc1}) m.put8(t+at,127);
    m.put8(t+0xc7,255); m.put8(t+0xc2,127);
    m.put8(t+0xbd,64); m.put8(t+0xbf,1);
    m.put8(t+0xc6,1); m.put8(t+0xc8,15);
    c->r3=extend(m.u32(globals+36));
    m.put16(t+0xa0,65535);
    for (Word at : {0x9a,0xa2,0xa4}) m.put16(t+at,1);
    m.put32(t+16,~0u);
    c->r2=128;
    for (Word at : {0x9e,0xb0,0x98}) m.put16(t+at,128);
    m.putf(t+40,c->f0.fl);
    m.putf(t+108,1.f/32); m.putf(t+88,1);
    m.putf(t+92,1.f/255); m.putf(t+96,1.f/15);
    m.put16(t+0xa8,c->r4); m.put16(t+0x9c,c->r4);
    if (!c->r3) c->r3=extend(m.u32(globals+40));
    m.put32(t+124,c->r3);
    m.put8(t+0xc9,c->r7);
}

void choose_track_slot(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const Word bank=c->r4;
    c->r6=0;
    if (int32_t(c->r5)<0) {
        c->r3=extend(m.u32(tracks));
        for (;c->r6<4;c->r6++,c->r3=extend(c->r3+trackSize))
            if (!m.u32(c->r3+4)) { c->r2=c->r6; return; }
    }
    const auto count=[&] {
        c->r7=extend(m.u32(globals));
        c->r6=4;
        c->r3=extend(m.u32(extraTracks));
        return int32_t(c->r7);
    };
    const int size=count();
    for (;int(c->r6)<size;c->r6++,c->r3=extend(c->r3+trackSize))
        if (!m.u32(c->r3+4)) { c->r2=c->r6; return; }

    // A later slot wins a tie between equal priorities.
    c->r6=4;
    c->r3=extend(m.u32(extraTracks));
    const auto last=m.s32(globals);
    int best=3, priority=INT32_MAX;
    if (last>4) c->r7=extend(c->r3+72);
    for (;int(c->r6)<last;c->r6++,c->r7=extend(c->r7+trackSize)) {
        if (!m.u32(c->r7+48)) continue;
        c->r3=extend(m.u32(c->r7));
        if (priority>=int32_t(c->r3)) {
            priority=int32_t(c->r3);
            best=int(c->r6);
        }
    }
    if (best>=4) { c->r2=best; return; }

    // This pass repeatedly checks the first secondary entry in the original.
    const int limit=count();
    const bool inUse=limit>4 && m.u32(c->r3+120);
    for (;int(c->r6)<limit;++c->r6) {
        if (!inUse && m.u32(c->r3+116)!=bank) { c->r2=c->r6; return; }
    }
    const int end=count();
    if (end>4) c->r7=extend(c->r3+128);
    for (;int(c->r6)<end;c->r6++,c->r7=extend(c->r7+trackSize)) {
        if (m.u32(c->r7-12)!=bank) continue;
        c->r3=extend(m.u32(m.u32(bank+12)+Word(c->r5)*4));
        if (m.u32(c->r7)==Word(c->r3)) { c->r2=c->r6; return; }
    }
    c->r3=extend(m.u32(globals)-4);
    if (!c->r3) { do_break(revision(0x8006c0e4,0x8006c134)); return; }
    if (int32_t(c->r3)==-1 && int32_t(c->r5)==INT32_MIN) {
        do_break(revision(0x8006c0fc,0x8006c14c)); return;
    }
    c->r2=extend((int32_t(c->r5)%int32_t(c->r3))+4u);
}

void relocate_pointer_array(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r3=0;
    for (int i=0;i<int32_t(c->r6);i++) {
        const auto offset=m.u32(c->r4);
        if (offset) m.put32(c->r4,offset+c->r5);
        c->r4=extend(c->r4+4);
        c->r3=i+1;
        c->r2=0;
    }
}
void relocate_sample_bank(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,48,3,32);
    const Word bank=c->r4;
    c->r16=c->r17=c->r4; c->r18=c->r5;
    c->r2=extend(f.u32(bank+16));
    c->r3=extend(0x80000000);
    if (int32_t(c->r2)>=0) {
        c->r4=extend(bank+36); c->r5=c->r16; c->r6=3;
        c->r2|=c->r3;
        f.put32(bank+16,c->r2);
        constexpr auto relocate=revision(0x8006c110,0x8006c160);
        f.call(relocate);
        c->r4=extend(f.u32(bank+44));
        c->r6=extend(f.u32(bank+32)); c->r5=c->r16;
        f.call(relocate);
        c->r2=extend(f.u32(bank+32));
        c->r6=0;
        if (int32_t(c->r2)>0) {
            const auto scale=constant(f,revision(0x80093fc8,0x80094028));
            c->r7=extend(0xff000000); c->r5=0;
            do {
                const Word tuning=f.u32(bank+40)+Word(c->r5);
                c->r4=extend(tuning);
                c->f0.d=double(f.s8(tuning))/scale;
                c->f0.fl=float(c->f0.d);
                f.putf(tuning,c->f0.fl);
                c->r3=extend(f.u8(f.u32(bank+36)+c->r6)-48u);
                c->f0.fl=f.f32(tuning)+float(int8_t(c->r3));
                f.putf(tuning,c->f0.fl);
                auto sample=[&]{ return f.u32(f.u32(bank+44)+c->r5); };
                c->r4=extend(sample());
                if (!f.u8(c->r4+9)) {
                    const auto ptr=f.u32(c->r4);
                    c->r3=extend(ptr+c->r18);
                    if ((ptr&0xff000000)!=0xff000000) f.put32(c->r4,c->r3);
                    f.put8(sample()+9,1);
                    c->r3=extend(sample());
                    if (auto loop=f.u32(c->r3+12)) f.put32(c->r3+12,loop+bank);
                    c->r3=extend(sample());
                    if (!f.u8(c->r3+8)) f.put32(c->r3+16,f.u32(c->r3+16)+bank);
                }
                const int count=f.s32(bank+32);
                c->r6++; c->r5+=4;
                c->r2=int32_t(c->r6)<count;
            } while (c->r2);
        }
        f.call(revision(0x80075b70,0x80075bc0));
    }
    f.finish();
}

void start_sample_track(uint8_t* ram,recomp_context* c) {
    Frame f(ram,c,__func__,48,6);
    c->r17=extend(f.u32(f.frame+64)); c->r18=extend(f.u32(f.frame+68));
    c->r19=c->r4; c->r20=c->r5; c->r21=c->r6; c->r16=c->r7;
    f.call(revision(0x8006be0c,0x8006be5c));
    const auto id=f.u32(globals+28);
    const Word track=c->r19;
    f.put16(track+0xa6,c->r21);
    f.put32(track+120,c->r20);
    f.put16(track+0x9e,c->r16); f.put16(track+0xb0,c->r17);
    f.put32(track+68,id); f.put32(track+72,c->r18);
    c->r3=extend(f.u32(c->r20+16));
    f.put32(globals+28,id+1);
    if (c->r3) f.put32(track+124,c->r3);
    const auto ptr=f.u32(c->r20+24+8*Word(c->r21));
    f.put32(track+128,ptr); f.put32(track+4,ptr);
    c->r2=extend(f.u32(track+68));
    f.finish();
}
} // namespace recovered
