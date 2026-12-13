#include "audio.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::audio;

bool updateSource(const Frame& frame,Address body,Address emitter) {
    const auto mem=frame.mem;
    if(!emitter || !frame.call(voicePlaying,{mem.u32(emitter+source::voice)})) return false;
    if(mem.u32(emitter+source::frozen)) return true;

    const bool useRegion=mem.u32(emitter+source::useRegion)!=0;
    const Address location=useRegion ? emitter+source::position : body+actor::position;
    float offset=0;
    if(frame.call(spatialize,{listener,location,emitter+source::level,
                              emitter+source::pan,emitter+source::distance})) {
        if(useRegion && !frame.call(testRegion,{emitter,body+actor::position})) {
            mem.put32(emitter+source::level,0);
        } else {
            frame.call(doppler,{emitter,mem.u32(emitter+source::distance)});
            offset=frame.cpu.f0.fl;
        }
    }
    const auto voice=[&] { return mem.u32(emitter+source::voice); };
    frame.call(setVolume,{voice(),mem.u32(emitter+source::level)});
    frame.call(setPan,{voice(),mem.u32(emitter+source::pan)});
    const float pitch=limitPitch(mem,frame.cpu,offset+mem.f32(emitter+source::pitch),data(0x80092CF8));
    frame.call(setPitch,{voice(),std::bit_cast<Word>(pitch)});
    return true;
}
} // namespace

void release_sound_source(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::s0,Frame::ra});
    const auto mem=frame.mem;
    const Address emitter=Word(ctx->r4);
    frame.call(stopVoice,{mem.u32(emitter+source::voice),0});
    const Address head=mem.u32(emitterList);
    ctx->r3=extend(head);
    if(head==emitter) {
        mem.put32(emitterList,mem.u32(emitter+source::next));
    } else {
        Address previous=0;
        for(Address current=head; current; current=mem.u32(current+source::next)) {
            if(current==emitter) {
                mem.put32(previous+source::next,mem.u32(emitter+source::next));
                break;
            }
            previous=current;
        }
        ctx->r3=0;
    }
    frame.call(scene::release,{emitter});
}

void set_source_pitch(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const float value=std::bit_cast<float>(Word(ctx->r5));
    const float pitch=limitPitch(mem,*ctx,value,data(0x80092CE8));
    mem.putf(Word(ctx->r4)+source::pitch,pitch);
}

void set_source_option(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const Address emitter=Word(ctx->r4);
    const Word option=Word(ctx->r5), previous=frame.mem.u32(emitter+source::parameter);
    ctx->r3=extend(emitter);
    ctx->r2=extend(previous);
    if(previous!=option) {
        const Word voice=frame.mem.u32(emitter+source::voice);
        frame.mem.put32(emitter+source::parameter,option);
        frame.call(setOption,{voice,option});
    }
}

void update_sound_source(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x18,{Frame::s1,Frame::s0,Frame::ra});
    FloatingFrame floating(frame,0x28,1);
    ctx->r2=updateSource(frame,Word(ctx->r4),Word(ctx->r5));
}

void update_sound_sources(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::s0,Frame::ra});
    const auto mem=frame.mem;
    for(Address item=mem.u32(emitterList); item; item=mem.u32(item+source::next))
        frame.call(0x80039C48,{mem.u32(item+source::body),item});
}

void suspend_sound_sources(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra,Frame::s0});
    const auto mem=frame.mem;
    frame.call(engine(0x80069FA8),{1,0});
    for(Address item=mem.u32(emitterList); item; item=mem.u32(item+source::next)) {
        frame.call(stopVoice,{mem.u32(item+source::voice),0});
        mem.put32(item+source::voice,0);
    }
}

void resume_sound_sources(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s0,Frame::ra,Frame::s1});
    const auto mem=frame.mem;
    // Fred, we got you OUT of the coffin. Quit knocking.
    // Both US releases leave the coffin's sound (0x118) linked after the rescue.
    // Resuming replays every linked source, even the ones that already finished.
    for(Address item=mem.u32(emitterList); item; item=mem.u32(item+source::next)) {
        const Word voice=frame.call(startVoice,{mem.u32(item+source::sound),mem.u32(item+source::level),
                                               mem.u32(item+source::pan),0,Word(-1)});
        mem.put32(item+source::voice,voice);
    }
}

void play_sound_effect(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x40,0x28,{Frame::s2,Frame::s1,Frame::s3,Frame::s0,Frame::ra});
    const auto mem=frame.mem;
    const Address body=Word(ctx->r4);
    const Word sound=Word(ctx->r5), option=Word(ctx->r6), volume=Word(ctx->r7);
    ctx->r3=extend(body);
    Word level=volume>>5, pan=128;
    if(body) {
        const Address mix=frame.sp+0x18;
        if(!frame.call(spatialize,{listener,body+actor::position,mix,mix+4,mix+8})) {
            ctx->r2=0;
            return;
        }
        level=(mem.u32(mix)*volume)>>12;
        pan=mem.u32(mix+4);
    }
    mem.put32(frame.sp+0x18,level);
    const Word voice=frame.call(startVoice,{sound,level,pan,0,Word(-1)});
    if(voice && option) frame.call(setOption,{voice,option});
    ctx->r2=extend(voice);
}

void update_listener_position(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Address src=Word(ctx->r4);
    const Word x=mem.u32(src), y=mem.u32(src+4), z=mem.u32(src+8);
    mem.put32(listener,x);
    mem.put32(listener+4,y);
    mem.put32(listener+8,z);
    ctx->r2=extend(x);
    ctx->r3=extend(y);
}

void update_listener_orientation(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    frame.call(engine(0x800589D0),{Word(ctx->r4),orientation});
}
} // namespace recovered
