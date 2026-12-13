#include "scene.hpp"

namespace recovered {
void set_cutscene_camera(uint8_t* ram,recomp_context* ctx) {
    using namespace player;
    using scene::data;
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s2,Frame::s0,Frame::s1,Frame::ra});
    auto mem=frame.mem;
    const Address director=Word(ctx->r4), camera=Word(ctx->r5);
    frame.call(0x80039F78,{camera+0x10});
    frame.call(scene::engine(0x80055DDC),{director+0xAC,camera+0x10,camera+0x1C,camera+0x28});
    frame.call(scene::engine(0x80062F1C),{mem.u32(camera+0x34),mem.u32(camera+0x38),
                                         mem.u32(camera+0x3C),world::projection});

    constexpr Address brightness=data(0x800B3238), lights=data(0x80084970);
    const uint8_t red=mem.u8(camera+0x48);
    Word intensity=mem.u32(brightness);
    const Word fog=(mem.u32(camera+0x40)*mem.u32(data(0x800C0664)))>>12;
    mem.put8(data(0x800B322C),red);
    mem.put8(data(0x800C0260),mem.u8(camera+0x49));
    const uint8_t blue=mem.u8(camera+0x4A);
    mem.put32(data(0x800B2F70),mem.u32(camera+0x44));
    mem.put8(data(0x800B323C),blue);
    mem.put32(data(0x800BAFA0),fog);

    // One background tint, one ambient light and three directional lights.
    // Each N64 light stores a color twice, followed by its direction if any.
    const Address rgb=frame.sp+0x10;
    Word fourth=blue;
    for(unsigned i=0;i<5;++i) {
        frame.call(0x800443A0,{intensity,camera+0x4C+4*i,rgb,fourth});
        if(i<4) intensity=mem.u32(brightness);
        const auto r=mem.u8(rgb), g=mem.u8(rgb+1), b=mem.u8(rgb+2);
        ctx->r3=g;
        if(i<2) fourth=b;
        if(i==0) {
            mem.put8(data(0x800C1570),r); mem.put8(data(0x800BAF8C),g); mem.put8(data(0x800BB051),b);
            continue;
        }
        const Address light=i==1 ? lights : lights+8+16*(i-2);
        mem.put8(light+3,0); mem.put8(light+7,0);
        for(Word offset:{0u,4u}) {
            mem.put8(light+offset,r); mem.put8(light+offset+1,g); mem.put8(light+offset+2,b);
        }
        if(i>=2) {
            const Address direction=camera+0x60+4*(i-2);
            mem.put8(light+8,mem.u8(direction));
            mem.put8(light+9,mem.u8(direction+1));
            const uint8_t z=mem.u8(direction+2);
            mem.put8(light+11,0);
            mem.put8(light+10,z);
            ctx->r2=z;
        }
    }
}
} // namespace recovered
