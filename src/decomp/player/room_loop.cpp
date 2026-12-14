#include "scene.hpp"
#include "frame_events.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::scene;
constexpr Address queue = data(0x800C0768), receive = engine(0x800766D0);
constexpr Address pendingFade = data(0x800B2DE4), fadeAlpha = data(0x800BFB08);
constexpr Address hudHidden = data(0x800BAF90), inputLocked = data(0x800BB110);
constexpr Address musicActive = data(0x800BFB20), musicHandle = data(0x800B3220);
constexpr Address backdrop = data(0x800B2DE0), refresh = data(0x800BAFA4);
constexpr Address updateCount = data(0x800BB240);

struct RoomLoop {
    const Frame& frame;
    Memory mem;
    Word inFlight = 0;
    bool pause = false, inventory = false, busy = false;

    void run() {
        mem.put32(updateCount,0);
        const Address message = frame.sp+0x20;
        while(frame.call(receive,{queue,message,0})==Word(-1)) {}
        while(!mem.u32(events) || inFlight || mem.u32(pendingFade)) {
            openMenus();
            frame.call(receive,{queue,message,1});
            switch(mem.s16(mem.u32(message))) {
            case 1: retrace(); break;
            case 2: --inFlight; break;
            case 3:
                frame.call(engine(0x80069FA8),{3,0});
                inFlight+=3;
                mem.put32(events,1);
                mem.put32(finishRoom,1);
                break;
            }
        }
        caper::timing::notify(caper::timing::Event::suspend);
        mem.put32(finishRoom,0);
        frame.cpu.r2=1;
        frame.cpu.r3=0;
    }

    void openMenus() {
        if(mem.u32(events)) pause=inventory=false;
        if((pause || inventory) && !inFlight)
            caper::timing::notify(caper::timing::Event::suspend);
        if(pause && !inFlight) {
            pause=false;
            if(mem.u32(musicActive)) {
                const Word handle=mem.u32(musicHandle);
                frame.cpu.r4=extend(handle);
                if(handle) frame.call(engine(0x8006A200),{handle,0});
            }
            frame.call(0x80039DE8);
            const Address image=mem.u32(backdrop);
            frame.cpu.r5=extend(image);
            if(image) frame.call(engine(0x80060740),{mem.u32(world::archive),image});
            frame.call(0x8005027C);
            if(mem.u32(refresh)) {
                mem.put32(refresh,0);
                frame.call(0x80054998,{1});
            }
            if(mem.u32(backdrop)) {
                const Address restored=frame.call(findTexture,{mem.u32(world::archive),data(0x800B2F78)});
                mem.put32(backdrop,restored);
            }
            if(!mem.u32(events)) frame.call(0x80039E3C);
            if(mem.u32(musicActive)) {
                const Word handle=mem.u32(musicHandle);
                frame.cpu.r4=extend(handle);
                if(handle) {
                    if(mem.u32(events)) return;
                    frame.call(engine(0x8006A200),{handle,128});
                }
            }
        }
        if(!mem.u32(events) && inventory && !inFlight) {
            inventory=false;
            frame.call(0x80048FC0);
        }
    }

    bool menusAllowed() const {
        return !mem.u32(pendingFade) && !mem.u8(fadeAlpha) &&
               !mem.u32(screenMode) && !mem.u32(hudHidden);
    }

    void readShortcuts() {
        if(mem.u32(pendingFade)) return;
        constexpr Word start=0x1000, trigger=0x2000, shoulder=0x10;
        if(!mem.u8(fadeAlpha) && !mem.u32(screenMode) && !mem.u32(hudHidden) &&
           (mem.u16(world::pad)&start) && !(mem.u16(world::previousButtons)&start) &&
           !mem.u32(events) && !mem.u32(inputLocked) && !busy)
            pause=true;
        // Inventory can open during the audio wait. A simultaneous Start edge
        // has priority if the pause menu is available.
        if(!menusAllowed()) return;
        const Word held=mem.u16(world::pad);
        const auto pressed=[&](Word bit) {
            return (held&bit) && !(mem.u16(world::previousButtons)&bit);
        };
        if((pressed(trigger) || pressed(shoulder)) && !mem.u32(events) &&
           !mem.u32(inputLocked) && !pause)
            inventory=true;
    }

    void tickScripts() const {
        if(!mem.u32(hudHidden) && mem.u32(screenMode)!=3) {
            const Address global=mem.u32(data(0x80094804));
            if(global) frame.call(0x80042520,{global,0,data(0x800B2DE8),0,0,0,0});
            const Address local=mem.u32(data(0x80094800));
            frame.cpu.r4=extend(local);
            frame.cpu.r5=0;
            if(local) {
                const Address state=roomStates+stateSize*mem.u32(room);
                frame.call(0x80042558,{local,0,state,0,0,0,0});
            }
        }
        frame.call(engine(0x8005B448));
        frame.call(0x80039DA8);
    }

    void tick() {
        if(int32_t(inFlight)<2) caper::timing::notify(caper::timing::Event::begin);
        pollPad(frame);
        readShortcuts();
        frame.call(0x8003BB98,{world::pad,world::previousButtons,inFlight});
        if(!mem.u32(events) && !pause && !inventory) tickScripts();
        mem.put32(updateCount,mem.u32(updateCount)+1);
        if(int32_t(inFlight)<2) {
            frame.call(engine(0x80060D4C),{world::projection,1});
            frame.call(0x8003CF5C,{0});
            frame.call(engine(0x80061284),{queue});
            ++inFlight;
        }
    }

    void retrace() {
        if(!(mem.u32(frameNumber)&1)) busy=frame.call(0x8003A224)!=0;
        if((!mem.u32(events) || mem.u32(pendingFade)) && !pause && !inventory &&
           !(mem.u32(frameNumber)&1))
            tick();
        const Word frameIndex=mem.u32(frameNumber), time=mem.u32(elapsed);
        mem.put32(frameNumber,frameIndex+1);
        mem.put32(elapsed,time+1);
    }
};
} // namespace

void run_room_loop(uint8_t* ram,CpuContext* ctx) {
    Frame frame(ram,ctx,__func__,0x48,0x28,{Frame::s4,Frame::s5,Frame::s1,Frame::s6,
                                          Frame::s0,Frame::ra,Frame::s3,Frame::s2});
    RoomLoop{frame,frame.mem}.run();
}
} // namespace recovered
