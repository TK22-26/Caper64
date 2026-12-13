#include "scene.hpp"
#include <cmath>

namespace recovered {
void draw_horizon(uint8_t* ram,recomp_context* ctx) {
    using namespace player;
    using scene::data;
    Frame frame(ram,ctx,__func__,0x70,0x48,{Frame::s7,Frame::s3,Frame::ra,Frame::s6,
                                            Frame::s5,Frame::s4,Frame::s2,Frame::s1,Frame::s0});
    auto mem=frame.mem;
    const Address texture=Word(ctx->r4), view=Word(ctx->r5);
    const Address forward=frame.sp+0x28, axis=frame.sp+0x38;
    mem.put32(forward+4,0);
    mem.put32(forward,0);
    mem.put32(forward+8,32767);
    frame.call(entry::transform,{data(0x800C0900),forward,axis});
    const Word z=mem.u32(axis+8);
    const float x=float(mem.s32(axis));
    ctx->f0.fl=x*x;
    ctx->f12.fl=ctx->f0.fl+float(int32_t(z*z));
    float distance=std::sqrt(ctx->f12.fl);
    if(std::isnan(distance)) {
        frame.call(scene::engine(0x800761F0));
        distance=ctx->f0.fl;
    }
    const int horizontal=TRUNC_W_S(distance);
    const int vertical=int32_t(mem.u32(axis+4)*mem.u32(view+0x68));
    if(vertical==INT32_MIN && horizontal==-1) { do_break(0x8003B7C4); return; }
    const Word elevation=horizontal ? Word(vertical/horizontal) : Word(vertical);
    const Word half=Word(mem.s32(view+0x48)/2), origin=mem.u32(view+0x50);
    const Word horizon=half-elevation+origin;
    const int height=mem.s32(view+0x48);
    if(!height) { do_break(0x8003B854); return; }
    ctx->f0.fl=320.0f/float(height)/std::bit_cast<float>(0x3FAAAAABu)*1024.0f;
    const Word dx=Word(TRUNC_W_S(ctx->f0.fl));
    const int dy=245760/height;
    ctx->r2=245760;
    ctx->r3=extend(origin);
    ctx->r5=extend(Word(height));
    if(int32_t(horizon)<0) return;

    // Anchor the texture's horizon row to the projected camera horizon.
    // Crop against both edges of the current viewport in fixed-point units.
    const float scale=1.0f/(float(dy)/1024.0f);
    const Word rows=mem.u16(texture+4), sky=mem.u32(data(0x800BB040));
    ctx->r3=extend(sky);
    const float lower=float(int32_t(rows-sky))*scale;
    const float upper=float(int32_t(sky))*scale;
    const Word viewport=mem.u32(view+0x50);
    Word top=horizon-Word(TRUNC_W_S(lower)), bottom=horizon+Word(TRUNC_W_S(upper));
    ctx->f0.u32l=Word(TRUNC_W_S(upper));
    Word first=0;
    if(int32_t(top)<int32_t(viewport)) {
        ctx->f0.fl=float(int32_t(viewport-top))*(1.0f/scale)*1024.0f;
        first=Word(TRUNC_W_S(ctx->f0.fl));
        top=viewport;
    }
    if(height<int32_t(bottom)) bottom=Word(height);
    ctx->r2=extend(dx-1024);
    if(int32_t(top)>=int32_t(bottom)) return;
    const float ratio=1.0f-float(int32_t(dx-1024))/1024.0f;
    const int width=mem.s32(view+0x44);
    ctx->r3=Word(width)>>31;
    ctx->f0.fl=float(width/2)*ratio;
    const Word center=Word(TRUNC_W_S(ctx->f0.fl));
    const Word yaw=frame.call(0x800493A4,{mem.u32(world::playerBody)});
    const Word start=center+((-yaw>>3)&0x1FF);
    frame.call(0x8003ADDC,{texture,0,top,mem.u32(view+0x44),bottom-top,start,first,dx,Word(dy)});
}
} // namespace recovered
