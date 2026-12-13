#include "script.hpp"

namespace recovered::player {
namespace {
struct TitleLoop {
    const Frame& frame;
    Memory mem;
    recomp_context& cpu;
    static constexpr Address song=scene::data(0x800C156C), voice=scene::data(0x800C0D70);
    static constexpr Address credits=scene::data(0x800BAFA4), start=scene::data(0x800B321C);
    static constexpr Address resume=scene::data(0x800BB054), titleMenu=0x800502AC;
    TitleLoop(const Frame& source) : frame(source),mem(source.mem),cpu(source.cpu) {}

    bool initialize() {
        using scene::data;
        using scene::engine;
        mem.put32(data(0x800BB488),mem.u32(data(0x800C01D0)));
        if(!frame.call(0x80038A8C) || !frame.call(0x8003A4F8) || !frame.call(engine(0x80063534))) return false;
        frame.call(0x8003A640);
        const Word first=data(0x00A8DDE0), end=data(0x00D0D390);
        if(!frame.call(engine(0x8006091C),{mem.u32(world::archive),first,end-first,end})) return false;
        if(!frame.call(0x80042844) || !frame.call(0x8003A410) || !frame.call(0x80048260)) return false;
        const Word offset=mem.u32(data(0x800865E0)), limit=mem.u32(data(0x800865E4));
        const Address music=frame.call(scene::readBlock,{offset,limit-offset});
        mem.put32(song,music);
        if(!music) return false;
        mem.put32(script::activeSong,music);
        frame.call(0x80038940);
        frame.call(0x80051314);
        for(Word mask:{2u,8u,16u,64u}) frame.call(engine(0x800785C0),{mask});
        mem.put32(data(0x80086E80),30);
        mem.put32(data(0x80086E7C),85);
        frame.call(engine(0x80069B64),{2,30*327});
        frame.call(engine(0x80069B64),{1,mem.u32(data(0x80086E7C))*327});
        frame.call(0x8003A87C,{data(0x800845F0),4,30,120,25,data(0x80084600)});
        cpu.r18=extend(data(0x80084614));
        cpu.r19=extend(data(0x80084634));
        const Word playing=frame.call(engine(0x80069B90),{mem.u32(song)});
        mem.put32(script::songHandle,playing);
        mem.put32(voice,playing);
        return true;
    }

    void showCredits() {
        mem.put32(credits,0);
        frame.call(0x80054998,{0});
        mem.put32(voice,mem.u32(script::songHandle));
    }

    void playEpisode(bool initial) {
        const Word current=mem.u32(voice);
        mem.put32(credits,0);
        if(initial) mem.put32(start,0);
        frame.call(0x8003A0C4,{current,0});
        mem.put32(script::activeSong,0); mem.put32(script::songHandle,0); mem.put32(voice,0);
        frame.call(0x8003E114);
        const Address music=mem.u32(song);
        mem.put32(script::activeSong,music);
        const Word id=frame.call(scene::engine(0x80069B90),{music});
        const Word ending=mem.u32(credits);
        cpu.r3=extend(ending);
        mem.put32(script::songHandle,id); mem.put32(voice,id);
        if(ending) showCredits();
    }

    void demo(Word index) {
        const Address record=scene::data(0x80084614)+52*index;
        mem.put32(script::activeSong,0);
        mem.put32(script::songHandle,0);
        frame.call(script::copyString,{scene::roomName,record});
        frame.call(script::copyString,{scene::entranceName,record+16});
        const Word episode=mem.u32(record+48);
        cpu.r3=extend(episode);
        cpu.r16=extend(record+32);
        mem.put32(scene::data(0x800BFAC0),record+32);
        mem.put32(scene::demo,1);
        mem.put32(scene::episode,episode);
        cpu.r17=index+1;
        frame.call(0x8003E114);
        const Word handle=mem.u32(voice);
        const Address music=mem.u32(song);
        cpu.r3=extend(handle);
        cpu.r4=extend(music);
        mem.put32(script::songHandle,handle);
        mem.put32(script::activeSong,music);
    }

    void run() {
        Word nextDemo=0;
        for(;;) {
            mem.put32(scene::room,0);
            mem.put32(scene::data(0x800BAF94),0);
            mem.put32(scene::episode,0);
            mem.put32(start,0);
            mem.put32(resume,0);
            mem.put32(credits,0);
            const Word idle=frame.call(titleMenu);
            cpu.r16=2*nextDemo;
            if(idle) {
                demo(nextDemo);
                nextDemo=(nextDemo+1)%5;
                cpu.r17=nextDemo;
            } else if(mem.u32(start)) playEpisode(true);
            else if(mem.u32(credits)) showCredits();
            else if(mem.u32(resume)) playEpisode(false);
        }
    }
};
}
}

namespace recovered {
void run_title_loop(uint8_t* ram,recomp_context* ctx) {
    using namespace player;
    Frame frame(ram,ctx,__func__,0x30,0x18,{Frame::s1,Frame::ra,Frame::s3,Frame::s2,Frame::s0});
    ctx->r17=0;
    TitleLoop title(frame);
    if(title.initialize()) {
        frame.suspended=true;
        title.run();
    }
}
} // namespace recovered
