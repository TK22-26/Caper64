#include "audio.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::audio;
constexpr Address info = data(0x800BB814), sequences = data(0x800B3218), instruments = data(0x800BBA78);

Address loadAudioBlock(const Frame& frame,Word start,Word end,Address destination) {
    const Address block=frame.call(scene::readBlock,{start,end-start});
    frame.mem.put32(destination,block);
    return block;
}

bool loadAudioBanks(const Frame& frame) {
    constexpr Address relocate=engine(0x8006A454);
    const auto mem=frame.mem;
    const Address first=loadAudioBlock(frame,data(0x5CE90),data(0x619D0),info);
    if(!first) return false;
    frame.call(relocate,{first,data(0x619D0)});
    if(loadAudioBlock(frame,data(0x556140),data(0x558140),sequences)) {
        const Address bank=loadAudioBlock(frame,data(0x54B870),data(0x556140),instruments);
        if(bank) {
            frame.call(relocate,{bank,data(0x227580)});
            frame.call(engine(0x8006A61C),{mem.u32(sequences)});
            frame.call(engine(0x8006A6CC),{mem.u32(sequences),mem.u32(instruments)});
            return true;
        }
        frame.call(scene::release,{mem.u32(sequences)});
    }
    frame.call(scene::release,{mem.u32(info)});
    return false;
}
} // namespace

void load_audio_banks(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    ctx->r2=loadAudioBanks(frame);
}

void initialize_audio_runtime(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x60,0x58,{Frame::s0,Frame::ra});
    const auto mem=frame.mem;
    mem.put32(listener+8,0);
    mem.put32(listener+4,0);
    mem.put32(listener,0);
    for(Word index=0; index<8; ++index) {
        const Address ticket=data(0x800946E0)+20*index;
        for(Word field:{0u,8u,12u,4u}) mem.put32(ticket+field,0);
    }
    mem.put32(data(0x80094780),0);
    constexpr Word heapBytes=0x3D000;
    const Address heap=frame.call(0x80054CAC,{heapBytes});
    ctx->r3=extend(heap ? heapBytes : 0x30000);
    if(!heap) { ctx->r2=0; return; }

    mem.put32(emitterList,0);
    const Address settings=frame.sp+0x10;
    const Word values[]={0,30,data(0x800C0DC0),90,heap,heapBytes,0,0,0,
                         128,256,22050,0x1800,2,60,0x600,0};
    for(unsigned i=0; i<17; ++i) mem.put32(settings+4*i,values[i]);
    frame.call(engine(0x8006A6DC),{data(0x80084920),heap});
    const Word status=frame.call(engine(0x800698DC),{settings});
    if(status) frame.call(engine(0x8006A590),{2});
    ctx->r2=extend(status);
}

void reset_game_globals(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x38,0x28,{Frame::s1,Frame::s0,Frame::ra});
    const auto mem=frame.mem;
    mem.put32(world::archive,data(0x800BFAD0));
    const Address globals[]={
        data(0x800B2F88),world::controlStyle,scene::finishRoom,scene::demo,data(0x800BAFA4),
        data(0x800B321C),data(0x800B2DE0),scene::roomScript,scene::layers[0],scene::layers[1],
        data(0x800BB03C),scene::layers[3],scene::layers[2],scene::layerIndex,data(0x800BAF84),
        data(0x800C0864),data(0x800BAF90),data(0x800C1568),data(0x800BB110),data(0x800BB054),
        data(0x800BFB20),data(0x800B3220)
    };
    for(Address slot:globals) mem.put32(slot,0);
    for(Address channel:{data(0x800BFB08),data(0x800BB10C),data(0x800C0B42),data(0x800BAF80)})
        mem.put8(channel,0);
    frame.call(entry::project,{0x2AA,0x1555,50,4096,480,240,0,0,data(0x800BFD50)});
    frame.call(entry::project,{0x2AA,0x1555,50,4096,480,240,180,0,data(0x800B32B8)});
}
} // namespace recovered
