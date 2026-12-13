#include "scene.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::scene;

constexpr Address queue = data(0x800C0768), receive = engine(0x800766D0);
enum class Stage { appear, hold, disappear };
constexpr Word atLeastOne(Word frames) { return frames ? frames : 1; }

// This transition advances every other retrace, even while a display list is
// still pending. Skip can shorten either the current fade or the whole card.
struct TitleCards {
    const Frame& frame;
    Memory mem;
    const Address msg, list, count, holdTime, ticks, cursor, skipMap;
    Address texture = 0, canSkip = 0;
    Word fadeIn, fadeOut, remaining=0, index=0, pending=0;
    float alpha=0, delta=0;
    Stage stage=Stage::appear;
    bool done=false;

    TitleCards(const Frame& caller)
        : frame(caller), mem(frame.mem), msg(frame.sp+0x30), list(frame.sp+0x3C),
          count(frame.sp+0x44), holdTime(frame.sp+0x4C), ticks(frame.sp+0x54),
          cursor(frame.sp+0x5C), skipMap(frame.sp+0xCC),
          fadeIn(Word(frame.cpu.r6)), fadeOut(mem.u32(frame.sp+0xC8)) {}

    double constant(Address address) const {
        return std::bit_cast<double>(uint64_t(load_doubleword(mem.ram,extend(address),0)));
    }

    float rate(Address source,Word duration) const {
        auto& cpu = frame.cpu;
        cpu.f0.d=double(int32_t(duration));
        if(int32_t(duration)<0) cpu.f0.d+=cpu.f24.d;
        cpu.f0.d=double(float(cpu.f0.d));
        return float(constant(source)/cpu.f0.d);
    }

    void run() {
        auto& cpu = frame.cpu;
        mem.put32(list,Word(cpu.r4));
        const Address archive=mem.u32(world::archive);
        const Address names=mem.u32(list);
        mem.put32(count,Word(cpu.r5));
        mem.put32(holdTime,Word(cpu.r7));
        const Address first=mem.u32(names);
        for(Address channel:{data(0x800B322C),data(0x800C0260),data(0x800B323C)})
            mem.put8(channel,0);
        mem.put32(ticks,0);
        texture=frame.call(findTexture,{archive,first});
        if(!texture) { cpu.r2=!fadeIn; return; }

        remaining=fadeIn=atLeastOne(fadeIn);
        fadeOut=atLeastOne(fadeOut);
        mem.put32(holdTime,atLeastOne(mem.u32(holdTime)));
        cpu.f4.d=double(int32_t(fadeIn));
        if(int32_t(fadeIn)<0) cpu.f4.d+=constant(data(0x80093000));
        cpu.f0.d=double(float(cpu.f4.d));
        delta=float(constant(data(0x80093008))/cpu.f0.d);

        while(frame.call(receive,{queue,msg,0})==Word(-1)) {}
        cpu.f24.d=constant(data(0x80093010));
        mem.put32(cursor,mem.u32(list));
        canSkip=mem.u32(skipMap);
        do {
            frame.call(receive,{queue,msg,1});
            switch(mem.s16(mem.u32(msg))) {
            case 1: retrace(); break;
            case 2: --pending; break;
            case 3:
                frame.call(engine(0x80069FA8),{3,0});
                pending+=3;
                done=true;
                break;
            }
        } while(!done || pending);
        cpu.r2=cpu.r3=0;
        if(texture) frame.call(engine(0x80060740),{mem.u32(world::archive),texture});
    }

    bool skipRequested() const {
        if(mem.u32(skipMap) && !mem.u32(canSkip)) return false;
        const auto buttons=mem.u16(world::pad);
        for(Word bit:{0x1000u,0x8000u,0x4000u})
            if((buttons&bit) && !(mem.u16(world::previousButtons)&bit)) return true;
        return false;
    }

    void skip() {
        if(stage==Stage::disappear) {
            alpha=0;
            remaining=1;
        } else {
            stage=Stage::disappear;
            remaining=fadeOut;
            auto& duration=frame.cpu.f0;
            duration.d=double(int32_t(remaining));
            if(int32_t(remaining)<0) duration.d+=frame.cpu.f24.d;
            duration.fl=float(duration.d);
            delta=-alpha/duration.fl;
        }
    }

    void present() {
        constexpr Address lights=data(0x80084970);
        frame.call(engine(0x80060D4C),{data(0x800BFD50),1});
        frame.call(engine(0x800633C4),{lights,lights+8,mem.u32(data(0x800BB978))});
        const Word x=Word((480-int(mem.u16(texture)))/2);
        const Word y=Word((240-int(mem.u16(texture+4)))/2);
        frame.cpu.f0.u32l=Word(TRUNC_W_S(alpha));
        const Word opacity=frame.cpu.f0.u32l&255;
        frame.call(engine(0x80061F04),{texture,x,y,1024,1024,0,0,0,255,255,255,opacity});
        frame.call(engine(0x80061284),{queue});
        ++pending;
    }

    void nextCard() {
        ++index;
        mem.put32(cursor,mem.u32(cursor)+4);
        canSkip+=4;
        if(index>=mem.u32(count)) { done=true; return; }
        frame.call(engine(0x80060740),{mem.u32(world::archive),texture});
        const Address name=mem.u32(cursor);
        texture=frame.call(findTexture,{mem.u32(world::archive),mem.u32(name)});
        if(!texture) { done=true; return; }
        remaining=fadeIn;
        stage=Stage::appear;
        delta=rate(data(0x80093020),fadeIn);
    }

    void tick() {
        frame.call(0x8003A224);
        frame.cpu.r5=extend(world::pad);
        pollPad(frame);
        if(skipRequested()) skip();
        if(!pending) present();
        alpha+=delta;
        if(alpha>255) alpha=255;
        if(alpha<0) alpha=0;
        if(remaining--) return;
        switch(stage) {
        case Stage::appear:
            stage=Stage::hold;
            remaining=mem.u32(holdTime);
            alpha=255;
            delta=0;
            break;
        case Stage::hold:
            stage=Stage::disappear;
            remaining=fadeOut;
            alpha=255;
            delta=rate(data(0x80093018),fadeOut);
            break;
        case Stage::disappear:
            nextCard();
            break;
        }
    }

    void retrace() {
        if(!done) {
            const Word index=mem.u32(ticks);
            if(index&1) { mem.put32(ticks,index+1); return; }
            tick();
        }
        mem.put32(ticks,mem.u32(ticks)+1);
    }
};
} // namespace

void show_title_cards(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0xB8,0x60,{Frame::fp,Frame::s6,Frame::ra,Frame::s7,Frame::s5,
                                          Frame::s4,Frame::s3,Frame::s2,Frame::s1,Frame::s0});
    FloatingFrame floating(frame,0x88,6);
    TitleCards(frame).run();
}
} // namespace recovered
