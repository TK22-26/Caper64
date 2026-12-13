#include "mixer.hpp"

namespace recovered {
using namespace mixer;
namespace {
enum class Update : uint16_t {
    pitch=7, volume=11, pan=12, start=14, stop=15, effects=16
};

// All six controls allocate one timed message from the same free list.
// The 16-bit volume ramp has its own duration and pitch keeps raw float bits.
void send_update(uint8_t* ram,recomp_context* c,Update op) {
    const bool volume=op==Update::volume, pitch=op==Update::pitch;
    const Word voice=c->r4, value=c->r5;
    Call f(ram,c,__func__,volume?40:(op==Update::stop?24:32),volume?4:(pitch||op==Update::stop?1:2));
    if (pitch) {
        scooby_memory_write(ram,extend(f.base+24),8,c->f20.u64,__func__);
        c->f20.u32l=value;
    }
    if (volume) {
        c->r17=c->r4; c->r19=c->r5; c->r18=c->r6;
    } else if (op==Update::effects) {
        c->r17=c->r4; c->r16=c->r5;
    } else {
        c->r16=c->r4;
        if (!pitch && op!=Update::stop) c->r17=c->r5;
    }
    c->r2=extend(f.u32(voice+8));
    if (c->r2) {
        f.call(revision(0x80071078,0x800710c8));
        const Word msg=c->r2;
        if (volume) {
            c->r16=c->r2;
            c->r4=c->r18;
        } else c->r6=c->r2;
        if (msg) {
            const auto state=f.u32(driver);
            const auto source=f.u32(voice+8);
            const auto time=f.u32(state+28);
            const auto delay=f.u32(source+136);
            f.put16(msg+8,uint16_t(op));
            c->r2=uint16_t(op);
            c->r3=(op==Update::pan || volume)?extend(delay):extend(time+delay);
            switch (op) {
            case Update::volume:
                c->r2=extend(int16_t(value));
                f.put32(msg+12,c->r2);
                c->r5=extend(time+delay);
                f.put32(msg+4,c->r5);
                f.call(revision(0x800711a4,0x800711f4));
                f.put32(msg+16,c->r2);
                break;
            case Update::effects:
                f.put32(msg+4,c->r3);
                c->r2=(value&255)>127?127:value&255;
                f.put32(msg+12,c->r2);
                break;
            case Update::pan:
                c->r2=value&255;
                f.put32(msg+12,c->r2);
                break;
            case Update::start:
            case Update::pitch:
                f.put32(msg+12,value);
                break;
            case Update::stop:
                break;
            }
            f.put32(msg,0);
            if (!volume && op!=Update::effects) f.put32(msg+4,time+delay);
            if (op==Update::start) {
                c->r2=f.u16(voice+26);
                f.put16(msg+10,c->r2);
            }
            c->r4=extend(f.u32(voice+8));
            c->r5=3; c->r6=extend(msg);
            f.call(revision(0x8006ef18,0x8006ef68));
        }
    }
    f.finish();
    if (pitch) c->f20.u64=load_doubleword(ram,extend(f.base+24),0);
}
} // namespace
void set_voice_effect_mix(uint8_t* ram,recomp_context* c) { send_update(ram,c,Update::effects); }
void set_voice_pitch(uint8_t* ram,recomp_context* c) { send_update(ram,c,Update::pitch); }
void set_voice_pan(uint8_t* ram,recomp_context* c) { send_update(ram,c,Update::pan); }
void set_voice_volume(uint8_t* ram,recomp_context* c) { send_update(ram,c,Update::volume); }
void start_mixer_voice(uint8_t* ram,recomp_context* c) { send_update(ram,c,Update::start); }
void stop_mixer_voice(uint8_t* ram,recomp_context* c) { send_update(ram,c,Update::stop); }

void recycle_mixer_voices(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    c->r2=extend(m.u32(driver));
    Call f(ram,c,__func__,24,1);
    while ((c->r16=extend(f.u32(c->r2+20)))!=0) {
        c->r4=c->r16;
        f.call(revision(0x800752cc,0x8007531c));
        c->r5=extend(f.u32(driver)+4);
        c->r4=c->r16;
        f.call(revision(0x800752ac,0x800752fc));
        c->r2=extend(f.u32(driver));
    }
    f.finish();
}
void retire_mixer_voice(uint8_t* ram,recomp_context* c) {
    Call f(ram,c,__func__,24,1);
    c->r16=c->r4;
    f.call(revision(0x800752cc,0x8007531c));
    c->r5=extend(f.u32(driver)+20);
    c->r4=c->r16;
    f.call(revision(0x800752ac,0x800752fc));
    f.finish();
}
} // namespace recovered
