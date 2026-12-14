#include "audio.hpp"
#include <cmath>

namespace recovered {
using namespace player;
namespace {
using namespace player::audio;

struct SpatialMix {
    const Frame& frame;
    Memory mem;
    Address ear, source, volume, pan, distance;
    Address delta, squares, unit;

    bool withinRange(Word axis) const {
        const Word a=mem.u32(source+axis), b=mem.u32(ear+axis);
        const Word separation=a-b;
        mem.put32(delta+axis,separation);
        frame.cpu.r3=extend(b);
        const Word magnitude=int32_t(separation)<0 ? -separation : separation;
        return int32_t(magnitude)<8192;
    }

    Word direction(Word length) const {
        if(!length) return 128;
        Word components[3];
        for(unsigned i=0; i<3; ++i)
            components[i]=Word(int32_t(mem.u32(delta+4*i)<<6)/int32_t(length));
        for(unsigned i=0; i<3; ++i) mem.put32(unit+4*i,components[i]);
        frame.call(entry::transform,{orientation,unit,delta});
        return 128+mem.u32(delta);
    }

    bool compute() const {
        mem.put32(volume,0);
        mem.put32(pan,128);
        mem.put32(distance,0);
        if(!withinRange(0) || !withinRange(8) || !withinRange(4)) return false;
        frame.call(entry::squareAxes,{delta,squares});
        const Word x=mem.u32(squares), y=mem.u32(squares+4), z=mem.u32(squares+8);
        const Word squared=x+y+z;
        auto& cpu=frame.cpu;
        cpu.r3=int32_t(squared)>0x3FFFFFF;
        if(cpu.r3) return false;

        cpu.f0.fl=float(int32_t(squared));
        cpu.f12.fl=std::sqrt(cpu.f0.fl);
        if(std::isnan(cpu.f12.fl)) {
            cpu.f12.fl=cpu.f0.fl;
            frame.call(engine(0x800761F0));
            cpu.f12.fl=cpu.f0.fl;
        }
        const Word length=Word(TRUNC_W_S(cpu.f12.fl));
        cpu.f0.u32l=length;
        mem.put32(distance,length);
        const Word stereo=direction(length);
        const Word bounded=int32_t(length)<0 ? 0 : length>8192 ? 8192 : length;
        const Word level=mem.u32(data(0x80084720)+4*(bounded/64));
        mem.put32(volume,level);
        mem.put32(pan,stereo);
        cpu.r3=extend(stereo);
        return true;
    }
};
} // namespace

void spatialize_sound(uint8_t* ram,CpuContext* ctx) {
    Frame frame(ram,ctx,__func__,0x60,0x40,{Frame::s5,Frame::s3,Frame::s4,Frame::ra,
                                          Frame::s2,Frame::s1,Frame::s0});
    SpatialMix mix{frame,frame.mem,Word(ctx->r4),Word(ctx->r5),Word(ctx->r6),Word(ctx->r7),
                   frame.mem.u32(frame.sp+0x70),frame.sp+0x20,frame.sp+0x30,frame.sp+0x10};
    ctx->r2=mix.compute();
}

void sound_doppler_offset(uint8_t* ram,CpuContext* ctx) {
    Memory mem{ram,__func__};
    const Address previous=Word(ctx->r4)+0x34;
    const Word prior=mem.u32(previous), current=Word(ctx->r5);
    ctx->f2.d=constant(mem,data(0x80092CE0));
    const Word change=prior-current;
    ctx->r2=extend(change);
    ctx->f0.d=double(float(int32_t(change)))/ctx->f2.d;
    mem.put32(previous,current);
    ctx->f0.fl=float(ctx->f0.d);
}

void build_sound_cone(uint8_t* ram,CpuContext* ctx) {
    Frame frame(ram,ctx,__func__,0x98,0x88,{Frame::ra,Frame::s2,Frame::s1,Frame::s0});
    const auto mem=frame.mem;
    const Address emitter=Word(ctx->r4), position=Word(ctx->r5);
    const Word yaw=Word(ctx->r6), angle=2*(Word(ctx->r7)&0xFFE);
    const Address trig=data(0x80089E80)+angle;
    const int sine=mem.s16(trig), cosine=mem.s16(trig+2);
    if(!cosine) { do_break(0x8003954C); return; }
    const Word tangent=Word((sine*4096)/cosine);
    const Word width=Word(int32_t(tangent<<13)>>12);

    const Address angles=frame.sp+0x10, first=frame.sp+0x20, second=frame.sp+0x30;
    const Address basis=frame.sp+0x40;
    mem.put32(first+4,0);
    mem.put32(second+4,0);
    mem.put32(angles,0); mem.put32(angles+4,yaw); mem.put32(angles+8,0);
    mem.put32(first+8,Word(-8192)); mem.put32(second+8,Word(-8192));
    mem.put32(first,width); mem.put32(second,-width);
    frame.call(entry::rotate,{angles,basis,Word(ctx->r6),angle});
    frame.call(entry::transform,{basis,first,first});
    frame.call(entry::transform,{basis,second,second});
    mem.put32(emitter+0x1C,mem.u32(position));
    mem.put32(emitter+0x20,mem.u32(position+8));
    const auto endpoint=[&](Address corner,Address out) {
        const Word x=mem.u32(corner)+mem.u32(position);
        const Word z=mem.u32(corner+8), origin=mem.u32(position+8);
        mem.put32(out,x);
        mem.put32(out+4,z+origin);
        ctx->r2=extend(z+origin);
        ctx->r3=extend(origin);
    };
    endpoint(first,emitter+0x24);
    endpoint(second,emitter+0x2C);
}

void sound_cone_half_plane(uint8_t* ram,CpuContext* ctx) {
    Memory mem{ram,__func__};
    const float x=ctx->f12.fl, z=ctx->f14.fl;
    const float dx=std::bit_cast<float>(Word(ctx->r6))-x;
    const float dz=std::bit_cast<float>(Word(ctx->r7))-z;
    const float pz=mem.f32(Word(ctx->r29)+0x14)-z;
    const float px=mem.f32(Word(ctx->r29)+0x10)-x;
    const float left=pz*dx, right=px*dz;
    ctx->f0.d=double(left-right);
    if(ctx->mips3_float_mode) {
        ctx->f2.u32l=0;
        ctx->f3.u32l=0;
    } else {
        ctx->f2.u64=0;
    }
    ctx->r2=ctx->f0.d<=ctx->f2.d;
}

void inside_sound_cone(uint8_t* ram,CpuContext* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s0,Frame::s1,Frame::ra});
    const auto mem=frame.mem;
    const Address corners=Word(ctx->r4)+0x1C, point=Word(ctx->r5);
    for(Word i=0; i<3; ++i) {
        const Address start=corners+8*i, end=corners+8*((i+1)%3);
        ctx->f12.fl=float(mem.s32(start));
        ctx->f14.fl=float(mem.s32(start+4));
        ctx->r6=extend(std::bit_cast<Word>(float(mem.s32(end))));
        ctx->r7=extend(std::bit_cast<Word>(float(mem.s32(end+4))));
        mem.putf(frame.sp+0x10,float(mem.s32(point)));
        ctx->f0.fl=float(mem.s32(point+8));
        mem.putf(frame.sp+0x14,ctx->f0.fl);
        if(!frame.call(0x80039640)) { ctx->r2=0; return; }
    }
    ctx->r2=1;
}
} // namespace recovered
