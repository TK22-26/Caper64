#include "player.hpp"

namespace recovered {
using namespace player;
namespace {
constexpr Address hashName = revision(0x8005FAA4,0x8005FAF4);
constexpr Address compareName = revision(0x8007F920,0x8007F980);
constexpr Address textLength = revision(0x80076480,0x800764D0);
constexpr Address glyphAdvance = revision(0x80067710,0x80067760);
constexpr Address leadingSpaces = 0x8003E728;
constexpr Address fitLine = 0x8003E620;
} // namespace

// A bank contains a relocated directory with 256 buckets. Each bucket stores
// the index of its first name and a count. A value is an offset from the bank,
// while its key becomes an absolute pointer during relocation.
void resolve_text_key(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x10,{Frame::s4,Frame::s5,Frame::ra,Frame::s3,
                                          Frame::s2,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    const Address bank = Word(ctx->r4), key = Word(ctx->r5);
    const Word bucket = frame.call(hashName,{key})&0xFF;
    const Address directory = mem.u32(bank+4);
    const Address group = directory+8+4*bucket;
    const Word count = mem.u16(group+2);
    const Word first = mem.u16(group);
    const Address names = mem.u32(directory);
    ctx->r3 = extend(names);
    for(Word i=0; i<count; ++i) {
        const Address row = names+(first+i)*8;
        if(!frame.call(compareName,{mem.u32(row),key})) {
            ctx->r2 = extend(bank+mem.u32(row+4));
            ctx->r3 = 1;
            return;
        }
        ctx->r3 = i+1<count;
    }
    ctx->r2 = 0;
}

void relocate_text_directory(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Address bank = Word(ctx->r4);
    const Address directory = bank+mem.u32(bank+4);
    mem.put32(bank+4,directory);
    const Address names = bank+mem.u32(directory);
    const Word count = mem.u32(directory+4);
    mem.put32(directory,names);
    ctx->r2 = extend(names);
    ctx->r3 = extend(count);
    if(!count) return;
    Word i = 0;
    do {
        const Address key = names+8*i;
        mem.put32(key,bank+mem.u32(key));
        ++i;
    } while(i<mem.u32(directory+4));
    ctx->r2 = 0;
}

void count_leading_spaces(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Address text = Word(ctx->r4);
    Word offset = 0;
    while(offset<Word(ctx->r5) && mem.u8(text+offset)==' ') ++offset;
    ctx->r2 = ctx->r3 = extend(offset);
}

void measure_line_break(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x48,0x20,{Frame::fp,Frame::s4,Frame::s1,Frame::s3,Frame::s2,
                                          Frame::s6,Frame::s7,Frame::s5,Frame::ra,Frame::s0});
    const auto mem = frame.mem;
    const Address font = Word(ctx->r4);
    const Word limit = uint16_t(ctx->r7);
    const Address source = frame.sp+0x14, length = frame.sp+0x1C;
    mem.put32(source,Word(ctx->r5));
    mem.put32(length,Word(ctx->r6));
    Word lastSpace = 0, width = 0, index = 0;

    // The loop examines the byte at length as a sentinel. A forced break
    // consumes its CR. A wrap at whitespace leaves it for the next line.
    for(;;) {
        const Address cursor = mem.u32(source)+index;
        width += frame.call(glyphAdvance,{font,mem.u8(cursor)});
        const uint8_t ch = mem.u8(cursor);
        const Word end = mem.u32(length);
        if(ch=='\r') { ++index; break; }
        if(width>limit) {
            if(ch!=' ' && lastSpace) index = lastSpace;
            break;
        }
        if(ch==' ') lastSpace = index;
        if(index>=end) break;
        ++index;
    }
    ctx->r2 = extend(index);
    ctx->r3 = 0;
}

void measure_wrapped_height(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x10,{Frame::s2,Frame::s3,Frame::s5,Frame::s1,
                                          Frame::s4,Frame::ra,Frame::s0});
    const Address font = Word(ctx->r4), string = Word(ctx->r5);
    const Word width = uint16_t(ctx->r6);
    Word remaining = frame.call(textLength,{string}), cursor = 0, height = 0;
    while(remaining) {
        const Word spaces = frame.call(leadingSpaces,{string+cursor,remaining});
        remaining -= spaces;
        cursor += spaces;
        const Word n = frame.call(fitLine,{font,string+cursor,remaining,width});
        const Word ascent = frame.mem.u32(font+4);
        const Word descent = frame.mem.u32(font+8);
        ctx->r3 = extend(descent);
        height += ascent+descent;
        cursor += n;
        remaining -= n;
    }
    ctx->r2 = extend(height);
}
} // namespace recovered
