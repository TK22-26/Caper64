#include "script.hpp"

namespace recovered {
using namespace player;
using scene::data;
using scene::engine;
namespace {
constexpr Address savedFlags=data(0x80094888), savedVariables=data(0x80094870);
constexpr Address buttonSequences=data(0x80086D9C);
struct ScriptBuffer { Address slot; Word bytes; };
constexpr ScriptBuffer buffers[]={
    {script::flags,16},{savedFlags,16},{script::variables,32},{savedVariables,32}
};
}

void clear_script_buffers(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    for(const auto& buffer:buffers)
        frame.call(engine(0x80059830),{frame.mem.u32(buffer.slot),buffer.bytes,0});
    frame.mem.put32(script::songNumber,Word(-1));
    ctx->r2=extend(Word(-1));
}

void begin_episode_clock(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    frame.call(engine(0x80077BB0));
    frame.call(data(0x8007FF80),{Word(ctx->r2),Word(ctx->r3),0,46875000});
    frame.mem.put32(scene::elapsed,Word(ctx->r3));
    for(Address buffer:{script::episodeFlags,data(0x80094878)})
        frame.call(engine(0x80059830),{buffer,8,0});
}

void release_script_buffers(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    for(Address slot:{script::variables,script::flags,savedVariables,savedFlags})
        frame.call(scene::release,{frame.mem.u32(slot)});
}

void allocate_script_buffers(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    for(const auto& buffer:buffers) {
        const Address storage=frame.call(scene::allocate,{buffer.bytes});
        frame.mem.put32(buffer.slot,storage);
        if(!storage) return;
    }
    ctx->r2=1;
}

void toggle_courage_boost(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    frame.call(frame.mem.u32(data(0x800B2F88)) ? 0x8003BAD4 : 0x8003BA00);
}

void advance_episode(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    ctx->r2=1;
    if(mem.u32(scene::demo)) return;
    const Word next=mem.u32(scene::episode)+1;
    for(Address flag:{scene::events,scene::finishRoom,scene::exitEpisode}) mem.put32(flag,1);
    mem.put32(scene::episode,next);
    ctx->r3=next<4;
    if(!ctx->r3) mem.put32(scene::episode,0);
}

void toggle_button_code(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Address flag=data(0x80086D7C)+4*Word(ctx->r4);
    ctx->r2=mem.u32(flag)==0;
    mem.put32(flag,Word(ctx->r2));
}

// The eight sequences each have an independent cursor. Holding a button
// does not advance it. A fresh, unrelated press resets that sequence.
void scan_button_codes(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x10,{Frame::s4,Frame::s5,Frame::s2,Frame::s0,
                                            Frame::s1,Frame::s3,Frame::ra});
    auto mem=frame.mem;
    const Address now=Word(ctx->r4), previous=Word(ctx->r5);
    for(Word i=0;i<8;++i) {
        const Address sequence=buttonSequences+16*i;
        const Word cursor=mem.u32(sequence+4);
        const Address table=mem.u32(sequence+8);
        const Word buttons=mem.u16(now);
        const Word expected=mem.u32(table+4*cursor);
        const Word pressed=buttons&expected;
        ctx->r3=extend(pressed);
        ctx->r5=extend(cursor);
        if(pressed && !(mem.u16(previous)&expected)) {
            mem.put32(sequence+4,cursor+1);
            const Word matched=mem.u32(sequence+4), length=mem.u32(sequence);
            ctx->r3=extend(length);
            if(matched>=length) {
                mem.put32(sequence+4,0);
                frame.call(mem.u32(sequence+12),{i});
            }
        } else if(mem.u16(now) && !mem.u16(previous)) mem.put32(sequence+4,0);
    }
    ctx->r2=0;
}
} // namespace recovered
