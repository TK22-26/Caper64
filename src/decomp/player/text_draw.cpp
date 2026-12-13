#include "player.hpp"

namespace recovered {
using namespace player;
namespace {
constexpr Address displayHead = revision(0x800C0264,0x800C02C4);
constexpr Address glyphWidth = revision(0x8006775C,0x800677AC);
constexpr Address drawGlyphs = revision(0x80067ED0,0x80067F20);
constexpr Address textLength = revision(0x80076480,0x800764D0);
constexpr Address wrapLine = 0x8003E620, skipSpaces = 0x8003E728;
constexpr Word scissor = 0xED000000;

enum class Alignment : Word { left, center, right };

Word fixedCoordinate(float quarterPixels) {
    return Word(TRUNC_W_S(quarterPixels))&0xFFF;
}
Word packCorner(float x,float y) {
    return (fixedCoordinate(x)<<12)|fixedCoordinate(y);
}
void restoreScissor(const Frame& frame) {
    const Address p = frame.mem.u32(displayHead);
    frame.mem.put32(displayHead,p+8);
    frame.mem.put32(p,scissor);
    frame.mem.put32(p+4,0x007803C0); // (480,240) in unsigned 10.2 format
    frame.cpu.r2 = extend(scissor);
    frame.cpu.r3 = extend(p);
}

// The font baseline is an unsigned coordinate in the one-line entry point.
// Recover the float path including the original lookup used above INT32_MAX.
float baselineY(const Frame& frame,Word value,Address bias) {
    auto& cpu = frame.cpu;
    cpu.f4.d = double(int32_t(value));
    if(int32_t(value)<0) {
        cpu.f0.u64 = load_doubleword(frame.mem.ram,extend(bias),0);
        cpu.f4.d += cpu.f0.d;
    }
    cpu.f0.fl = float(cpu.f4.d)*4.0f;
    return cpu.f0.fl;
}

struct Paragraph {
    const Frame& frame;
    Memory mem;
    Address font, clip, args;
    Word left, baseline;
    Address stringSlot, alignmentSlot;

    void setClip() const {
        const float x = float(mem.s16(clip))*4.0f;
        const float y = float(mem.s16(clip+2))*4.0f;
        const Address p = mem.u32(displayHead);
        mem.put32(p,scissor|packCorner(x,y));
        const float right = float(mem.s16(clip)+mem.s16(clip+4))*4.0f;
        const float bottom = float(mem.s16(clip+2)+mem.s16(clip+6))*4.0f;
        for(unsigned i=0; i<4; ++i)
            mem.put8(frame.sp+0x3F+8*i,mem.u8(args+0x23+4*i));
        mem.put32(displayHead,p+8);
        mem.put32(p+4,packCorner(right,bottom));
        frame.cpu.f0.fl = bottom;
    }

    bool visible() const {
        const Word ascent = mem.u32(font+4);
        const int top = mem.s16(clip+2);
        const int bottom = top+mem.s16(clip+6);
        if(int32_t(baseline-ascent)>=bottom) return false;
        return int32_t(baseline+mem.u32(font+8))>=top;
    }

    void draw(Word remaining) {
        setClip();
        Word offset = 0, x = left;
        while(remaining) {
            const Word skip = frame.call(skipSpaces,{mem.u32(stringSlot)+offset,remaining});
            offset += skip;
            remaining -= skip;
            const Address line = mem.u32(stringSlot)+offset;
            const Word n = frame.call(wrapLine,{font,line,remaining,mem.u16(args+0x1A)});
            if(visible()) {
                const auto align = Alignment(mem.u32(alignmentSlot));
                if(align==Alignment::left) x = left;
                if(align==Alignment::center || align==Alignment::right) {
                    const Word used = frame.call(glyphWidth,{font,line,n});
                    const Word space = mem.u32(args+0x18)-used;
                    // Wrapped captions divide unsigned space. The single-line
                    // routine below instead divides signed space toward zero.
                    x = left + (align==Alignment::center ? space/2 : space);
                }
                const Address text = mem.u32(stringSlot)+offset;
                frame.call(drawGlyphs,{font,x,baseline,text,n,
                    mem.u8(frame.sp+0x3F),mem.u8(frame.sp+0x47),
                    mem.u8(frame.sp+0x4F),mem.u8(frame.sp+0x57)});
            }
            const Word ascent = mem.u32(font+4), descent = mem.u32(font+8);
            baseline += ascent+descent;
            offset += n;
            remaining -= n;
        }
        restoreScissor(frame);
    }
};
} // namespace

void draw_wrapped_span(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x80,0x58,{Frame::s7,Frame::ra,Frame::fp,Frame::s6,Frame::s5,
                                          Frame::s4,Frame::s3,Frame::s2,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    const Address args = frame.sp+0x80;
    const Address clip = mem.u32(args+0x1C);
    const Address text = frame.sp+0x2C, alignment = frame.sp+0x34;
    mem.put32(text,Word(ctx->r5));
    mem.put32(alignment,Word(ctx->r7));
    Paragraph paragraph{frame,mem,Word(ctx->r4),clip,args,mem.u32(args+0x10),
                        mem.u32(args+0x14),text,alignment};
    paragraph.draw(Word(ctx->r6));
}

void draw_wrapped_text(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x58,0x30,{Frame::s0,Frame::s3,Frame::s4,Frame::s5,Frame::s6,
                                          Frame::fp,Frame::s2,Frame::s1,Frame::s7,Frame::ra});
    const auto mem = frame.mem;
    const Address font = Word(ctx->r4), text = Word(ctx->r5);
    const Word align = Word(ctx->r6), x = Word(ctx->r7);
    const Address args = frame.sp+0x58;
    const Word y = mem.u32(args+0x10);
    const Word red=mem.u8(args+0x1F), green=mem.u8(args+0x23);
    const Word blue=mem.u8(args+0x27), alpha=mem.u8(args+0x2B);
    const Word length = frame.call(textLength,{text});
    const Word width = mem.u32(args+0x14);
    const Address clip = mem.u32(args+0x18);
    ctx->r3 = extend(clip);
    frame.call(0x8003E828,{font,text,length,align,x,y,width,clip,red,green,blue,alpha});
}

void draw_text_line(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x58,0x30,{Frame::s3,Frame::s5,Frame::s7,Frame::fp,Frame::s2,
                                          Frame::s6,Frame::s1,Frame::ra,Frame::s4,Frame::s0});
    const auto mem = frame.mem;
    const Address font = Word(ctx->r4), text = Word(ctx->r5);
    const Word length = Word(ctx->r6);
    const auto align = Alignment(Word(ctx->r7));
    const Address args = frame.sp+0x58;
    const Word left = mem.u32(args+0x10), y = mem.u32(args+0x14);
    const Word height = mem.u32(args+0x1C);
    const Word red = mem.u8(args+0x23), green = mem.u8(args+0x27);
    const Word blue = mem.u8(args+0x2B), alpha = mem.u8(args+0x2F);
    const Address p = mem.u32(displayHead);
    mem.put8(frame.sp+0x2F,uint8_t(blue));

    const Word top = y-mem.u32(font+4);
    mem.put32(displayHead,p+8);
    constexpr Address bias = revision(0x80093110,0x80093170);
    const float topQ = baselineY(frame,top,bias);
    const Word right = left+mem.u32(args+0x18);
    mem.put32(p,scissor|packCorner(float(int32_t(left))*4.0f,topQ));
    const Word bottom = y+height-mem.u32(font+4);
    const float bottomQ = baselineY(frame,bottom,bias+8);
    mem.put32(p+4,packCorner(float(int32_t(right))*4.0f,bottomQ));

    Word x = left;
    if(align==Alignment::center) {
        const Word used = frame.call(glyphWidth,{font,text,length});
        const int space = int32_t(mem.u32(args+0x18)-used);
        x += Word(space/2);
    } else if(align==Alignment::right) {
        x = right-frame.call(glyphWidth,{font,text,length});
    }
    frame.call(drawGlyphs,{font,x,y,text,length,red,green,mem.u8(frame.sp+0x2F),alpha});
    restoreScissor(frame);
}
} // namespace recovered
