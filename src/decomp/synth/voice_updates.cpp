#include "mixer.hpp"
namespace recovered {
using namespace mixer;
namespace {
constexpr Word gains=revision(0x800904f0,0x80090550);
constexpr Word adjust=revision(0x8006f31c,0x8006f36c);
constexpr Word control=revision(0x8006ef18,0x8006ef68);
constexpr Word configure=revision(0x8006f7b8,0x8006f808);
constexpr Word render=revision(0x8006efbc,0x8006f00c);
constexpr Word samples=184;

Word rounded_time(Word ticks) { return Word(int32_t(ticks+92)/184)*samples; }
Word squared_gain(Word gain) { return Word(int32_t(gain*gain)>>15); }

struct Block {
    Call& f;
    recomp_context& c;
    Word voice;
    Word current() { return f.u32(voice+124); }

    void mix(gpr length) {
        c.r4=c.r16;
        c.r5=extend(f.base+24); c.r6=extend(f.base+26);
        c.r7=length;
        f.put32(f.base+16,c.r18);
        f.call(render);
        c.r18=c.r2;
    }
    void set_pitch(Word message) {
        c.f0.u32l=f.u32(message+12);
        f.put32(voice+68,c.f0.u32l);
    }
    void set_wave(Word wave) {
        c.r6=extend(wave); c.r4=c.r16; c.r5=5;
        f.call(configure);
    }
    void pan(Word left,Word right) {
        const int index=f.s16(voice+88);
        const int level=f.s16(voice+90);
        const auto l=(level*f.s16(gains+2*index))>>15;
        const int mirror=127-f.s16(voice+88);
        f.put16(voice+left,l);
        const int volume=f.s16(voice+90);
        const auto r=(volume*f.s16(gains+mirror*2))>>15;
        f.put16(voice+right,r);
    }
    void start(Word msg) {
        c.r17=extend(msg);
        if (f.s16(msg+10)) f.put32(voice+72,1);
        set_wave(f.u32(msg+24));
        f.put32(voice+132,1); f.put32(voice+120,1); f.put32(voice+112,0);
        f.put32(voice+116,rounded_time(f.u32(msg+20)));
        f.put16(voice+90,squared_gain(f.s16(msg+16)));
        f.put16(voice+88,f.u8(msg+18));
        f.put16(voice+96,f.u16(gains+2*f.u8(msg+19)));
        f.put16(voice+98,f.u16(gains+2*(127-f.u8(msg+19))));
        if (f.u32(msg+20)) { f.put16(voice+92,1); f.put16(voice+94,1); }
        else pan(92,94);
        set_pitch(msg);
    }
    void update_levels() {
        mix(c.r19);
        c.r5=extend(f.u32(voice+112));
        if (int32_t(c.r5)>=f.s32(voice+116)) {
            pan(104,110);
            const auto limit=f.u32(voice+116);
            const auto l=f.u16(voice+104),r=f.u16(voice+110);
            f.put32(voice+112,limit);
            f.put16(voice+92,l); f.put16(voice+94,r);
        } else {
            c.r4=extend(f.s16(voice+92));
            c.r6=extend(f.s16(voice+102)); c.r7=f.u16(voice+100);
            f.call(adjust);
            c.r4=extend(f.s16(voice+94)); c.r5=extend(f.u32(voice+112));
            c.r6=extend(f.s16(voice+108)); c.r7=f.u16(voice+106);
            f.put16(voice+92,c.r2);
            f.call(adjust);
            f.put16(voice+94,c.r2);
        }
        if (!f.s16(voice+92)) f.put16(voice+92,1);
        if (!f.s16(voice+94)) f.put16(voice+94,1);
        auto msg=current();
        if (f.s16(msg+8)==12) f.put16(voice+88,f.u32(msg+12));
        if (f.s16(current()+8)==11) {
            const auto source=current();
            f.put32(voice+112,0);
            const auto volume=f.u32(source+12);
            const auto duration=current();
            f.put16(voice+90,squared_gain(volume));
            f.put32(voice+116,rounded_time(f.u32(duration+16)));
        }
        msg=current();
        c.r4=extend(msg);
        if (f.s16(msg+8)==16) {
            const auto level=f.u32(msg+12);
            const auto source=current();
            f.put16(voice+96,f.u16(gains+level*2));
            f.put16(voice+98,f.u16(gains+(127-f.u32(source+12))*2));
        }
        f.put32(voice+120,1);
    }
    void dispatch(int opcode) {
        switch (opcode) {
        case 0: {
            const auto msg=current();
            f.put32(f.u32(msg+12)+136,0);
            c.r4=extend(f.u32(msg+12));
            f.call(revision(0x8007111c,0x8007116c));
            break;
        }
        case 5: mix(c.r19); set_wave(f.u32(current()+12)); break;
        case 7: mix(c.r19); set_pitch(current()); break;
        case 8: mix(c.r19); f.put32(voice+72,1); break;
        case 11: case 12: case 16: update_levels(); break;
        case 13: start(current()); break;
        case 14: {
            const auto msg=current();
            if (f.s16(msg+10)) f.put32(voice+72,1);
            set_wave(f.u32(msg+12));
            f.put32(voice+132,1);
            break;
        }
        case 15:
            mix(c.r19);
            c.r4=c.r16; c.r5=4; c.r6=0;
            f.call(control);
            break;
        default: {
            mix(c.r19);
            const auto msg=current();
            c.r5=extend(f.s16(msg+8)); c.r6=extend(f.u32(msg+12));
            c.r4=c.r16;
            f.call(control);
            break;
        }
        }
    }
};
}
void render_voice_updates(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,72,9,32);
    Block block{f,*c,Word(c->r4)};
    c->r18=c->r6; c->r16=c->r4; c->r22=c->r5;
    c->r2=extend(block.current());
    c->r23=samples;
    f.put16(f.base+26,0); f.put16(f.base+24,0);
    if (c->r2) {
        c->r30=extend(0xb21642c9); c->r20=1; c->r21=extend(gains);
        do {
            c->r5=extend(block.current());
            c->r4=c->r22;
            c->r22=extend(f.u32(c->r5+4));
            c->r19=extend(rounded_time(c->r22-c->r4));
            if (!c->r19) c->r22=c->r4;
            if (int32_t(c->r23)<int32_t(c->r19)) break;
            c->r3=extend(f.s16(c->r5+8));
            block.dispatch(int32_t(c->r3));
            c->r5=extend(block.current());
            c->r23=extend(c->r23-c->r19);
            const auto offset=f.u16(f.base+26);
            c->r4=extend(f.u32(c->r5));
            c->r3=extend(c->r19*2); c->r2=extend(offset+c->r3);
            f.put16(f.base+26,c->r2);
            f.put32(c->r16+124,c->r4);
            if (!c->r4) f.put32(c->r16+128,0);
            c->r4=c->r5;
            f.call(revision(0x800710a4,0x800710f4));
            c->r2=extend(block.current());
        } while (c->r2);
    }
    block.mix(c->r23);
    const auto elapsed=f.s32(c->r16+112);
    c->r4=extend(f.u32(c->r16+116));
    c->r3=int32_t(c->r4)<elapsed;
    if (c->r3) f.put32(c->r16+112,c->r4);
    c->r2=c->r18;
    f.finish();
}
} // namespace recovered
