#include "scene.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::scene;
constexpr Address finish = data(0x800BB088);
constexpr Address commonState = data(0x800B2DE8), loadSaved = data(0x800BB054);
constexpr Address scriptTable = data(0x800C1548), script = data(0x80094804);
constexpr Address assets = data(0x800C065C);

void resetCourage(Memory mem) {
    mem.put8(data(0x800C0B40),128);
    mem.put8(data(0x800BAF9C),129);
    mem.put32(data(0x80086BC8),0);
    for(Address field:{data(0x800B3338),data(0x800BAF5C),data(0x800BB050)}) mem.put8(field,0);
    mem.put8(data(0x800BBA0C),224);
    for(Address field:{data(0x800C0DB8),data(0x800B3150),data(0x800C0861),
                       data(0x800BB9B5),data(0x800C0DA8)}) mem.put8(field,0);
    mem.put8(data(0x800B5812),255);
    mem.put8(data(0x800BAFC4),2);
    for(Address field:{data(0x800BB9BC),data(0x800C0D8C),data(0x800BFB24)}) mem.put8(field,0);
    for(Address field:{data(0x800B58F4),data(0x800C08F8),data(0x800C0860)}) mem.put8(field,224);
    mem.put8(data(0x800C0650),255);
    mem.put32(data(0x800B2F88),0);
    mem.put32(elapsed,0);
}

// Read the guest's 64-bit clock as hi/lo o32 return registers. Keep the
// division call visible to the runtime rather than substituting a host timer.
void readMicroseconds(const Frame& frame) {
    const Word high = frame.call(engine(0x80077BB0));
    const Word low = Word(frame.cpu.r3);
    frame.call(revision(0x8007FF80,0x8007FFE0),{(high<<6)|(low>>26),low<<6,0,3000});
}

void waitForAudio(const Frame& frame) {
    frame.call(0x8003A83C);
    while(frame.call(0x8003A224)) {
        readMicroseconds(frame);
        const Word until = Word(frame.cpu.r3)+30000;
        do {
            readMicroseconds(frame);
            frame.cpu.r4=frame.cpu.r2;
            frame.cpu.r5=frame.cpu.r3;
        } while(!frame.cpu.r4 && Word(frame.cpu.r5)<until);
    }
}

void startEpisode(const Frame& frame) {
    const auto mem = frame.mem;
    const Word playback = mem.u32(demo);
    frame.cpu.r3=extend(playback);
    resetCourage(mem);
    if(!playback) {
        frame.call(0x8003A7B0,{mem.u32(episode)+21});
        const Word offset = 4*mem.u32(episode);
        frame.cpu.r3=extend(offset);
        frame.call(0x8003A87C,{data(0x80086BB8)+offset,1,30,150,25,0});
        waitForAudio(frame);
    }
    frame.call(0x80042728);
    frame.call(engine(0x80059830),{commonState,stateSize,0});
    for(Word i=0; i<roomCount; ++i)
        frame.call(engine(0x80059830),{roomStates+i*stateSize,stateSize,0});
}

void playEpisode(const Frame& frame) {
    const auto mem = frame.mem;
    const bool playback = mem.u32(demo)!=0;
    mem.put32(data(0x800B2DE4),0);
    for(Address field:{data(0x800BAF80),data(0x800C0B42),data(0x800BB10C)}) mem.put8(field,0);
    mem.put8(data(0x800BFB08),255);
    mem.put32(data(0x800B2F64),0);
    mem.put32(data(0x800BB038),0);
    if(!playback) {
        const Word index = mem.u32(episode);
        const Address bank = mem.u32(scriptTable);
        const Address key = mem.u32(data(0x80086B58)+4*index);
        const Address program = frame.call(0x80042608,{bank,key});
        mem.put32(script,program);
        frame.cpu.r4 = extend(program);
        if(program) frame.call(0x800424EC,{program,0,commonState,0,0,0,0});
    }
    const bool saved = mem.u32(loadSaved)!=0;
    mem.put32(exitEpisode,0);
    if(saved) {
        mem.put32(loadSaved,0);
        frame.call(0x8003EE2C);
        frame.call(0x8003F1EC);
    }
    mem.put8(data(0x800BB250),0);
    frame.call(0x8003DFC4);
    frame.call(0x8003F41C);
}

struct Bank { Address ranges, slot; };
constexpr Bank banks[] = {
    {data(0x80086B18),data(0x800BBA7C)},
    {data(0x80086AF8),scriptTable},
    {data(0x80086B38),assets}
};

bool loadBank(const Frame& frame,const Bank& bank) {
    const auto mem = frame.mem;
    const Address pair = bank.ranges+8*mem.u32(episode);
    const Word start = mem.u32(pair), end = mem.u32(pair+4);
    const Address base = frame.call(readBlock,{start,end-start});
    mem.put32(bank.slot,base);
    if(!base) return false;
    frame.call(0x800426CC,{base});
    return true;
}

void runEpisode(const Frame& frame) {
    startEpisode(frame);
    if(!frame.call(0x800481BC)) return;
    const auto mem = frame.mem;
    // Only release banks which were successfully loaded, in reverse order.
    unsigned loaded=0;
    while(loaded<3 && loadBank(frame,banks[loaded])) ++loaded;
    if(loaded==3 && frame.call(engine(0x800675FC),{mem.u32(assets)})) {
        if(frame.call(0x8003DB8C)) playEpisode(frame);
        frame.call(engine(0x8006757C),{mem.u32(assets)});
    }
    while(loaded) frame.call(release,{mem.u32(banks[--loaded].slot)});
    frame.call(0x80048164);
}
} // namespace

void run_episode_loop(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x40,0x20,{Frame::ra,Frame::s5,Frame::s4,Frame::s3,
                                          Frame::s2,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    const Address archive = mem.u32(world::archive);
    mem.put32(finish,0);
    frame.call(engine(0x800607CC),{archive});
    frame.call(0x80042798);
    while(!mem.u32(finish)) runEpisode(frame);
    waitForAudio(frame);
}
} // namespace recovered
