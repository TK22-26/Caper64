#include "player.hpp"

namespace recovered {
using namespace player;

void scale_camera_rgb(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Word brightness = Word(ctx->r4);
    const Address source = Word(ctx->r5), target = Word(ctx->r6);
    for(unsigned i=0; i<3; ++i) {
        const Word scaled = (brightness*mem.u8(source+i))>>12;
        const bool fits = scaled<256;
        const auto value = uint8_t(fits ? scaled : 255);
        mem.put8(target+i,value);
        ctx->r2 = fits;
        ctx->r3 = value;
    }
}

namespace {
constexpr Address brightness = revision(0x800B3238,0x800B3298);
constexpr Address ambient = revision(0x80084970,0x800849D0);

struct RGB {
    uint8_t r, g, b;
    static RGB read(Memory mem,Address p) {
        return {mem.u8(p),mem.u8(p+1),mem.u8(p+2)};
    }
    void write(Memory mem, Address p) const {
        mem.put8(p,r);
        mem.put8(p+1,g);
        mem.put8(p+2,b);
    }
    // The N64 light record uses two copies of the same color. Both fourth
    // bytes are padding explicitly cleared by the original.
    void duplicate(Memory mem, Address p) const {
        mem.put8(p+3,0);
        mem.put8(p+7,0);
        write(mem,p);
        write(mem,p+4);
    }
};
} // namespace

void apply_camera_lighting(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x18,{Frame::s0,Frame::ra});
    const auto mem = frame.mem;
    const Address shot = Word(ctx->r5);
    ctx->r16 = extend(shot);
    const Address scratch = frame.sp+0x10;

    const uint8_t red = mem.u8(shot+0x48);
    Word gain = mem.u32(brightness);
    const Word range = (mem.u32(shot+0x40)*mem.u32(revision(0x800C0664,0x800C06C4)))>>12;
    mem.put8(revision(0x800B322C,0x800B328C),red);
    mem.put8(revision(0x800C0260,0x800C02C0),mem.u8(shot+0x49));
    const uint8_t blue = mem.u8(shot+0x4A);
    mem.put32(revision(0x800B2F70,0x800B2FD0),mem.u32(shot+0x44));
    mem.put8(revision(0x800B323C,0x800B329C),blue);
    mem.put32(revision(0x800BAFA0,0x800BB000),range);

    ctx->r3 = extend(range);
    frame.call(0x800497E0,{gain,shot+0x4C,scratch,blue});
    gain = mem.u32(brightness);
    const auto base = RGB::read(mem,scratch);
    ctx->r3 = base.g;
    ctx->r7 = base.b;
    mem.put8(revision(0x800C1570,0x800C15D0),base.r);
    mem.put8(revision(0x800BAF8C,0x800BAFEC),base.g);
    mem.put8(revision(0x800BB051,0x800BB0B1),base.b);

    // Ambient color, then three colored directional lights.
    for(unsigned i=0; i<4; ++i) {
        frame.call(0x800497E0,{gain,shot+0x50+i*4,scratch});
        if(i<3) gain = mem.u32(brightness);
        const auto color = RGB::read(mem,scratch);
        ctx->r3 = color.g;
        if(i==0) {
            ctx->r7 = color.b;
            color.duplicate(mem,ambient);
            continue;
        }
        const Address light = ambient+8+(i-1)*16;
        const Address direction = shot+0x60+(i-1)*4;
        color.duplicate(mem,light);
        mem.put8(light+8,mem.u8(direction));
        mem.put8(light+9,mem.u8(direction+1));
        const uint8_t z = mem.u8(direction+2);
        mem.put8(light+11,0);
        mem.put8(light+10,z);
        ctx->r2 = z;
    }
}
} // namespace recovered
