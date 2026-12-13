#include "scene.hpp"
#include <cmath>

namespace recovered::player {
namespace {
using scene::data;
constexpr Address displayHead=data(0x800C0264);
constexpr Word pipeSync=0xE7000000, loadSync=0xE6000000;
constexpr Word palette16=0x0703C000, palette256=0x073FC000;

// Keep the guest cursor writes for every 64-bit command. The game fills in
// some fields after reserving slots, especially the TLUT address and bounds.
struct BackgroundList {
    Memory mem;
    Address base;
    BackgroundList(Memory m) : mem(m),base(m.u32(displayHead)) {}
    void reserve(unsigned first,unsigned last) const {
        for(unsigned slot=first;slot<=last;++slot) mem.put32(displayHead,base+8*slot);
    }
    void high(unsigned slot,Word value) const {mem.put32(base+8*slot,value);}
    void low(unsigned slot,Word value) const {mem.put32(base+8*slot+4,value);}
    void command(unsigned slot,Word opcode,Word argument=0) const {high(slot,opcode);low(slot,argument);}
    void begin() const {
        reserve(1,6);
        command(0,pipeSync);
        command(1,0xE3000A01);
        command(2,0xE3001201);
        command(3,0xE3001001);
        command(4,0xE3000F00);
        command(5,0xD9DDFBFA);
        reserve(7,7);
        command(6,0xE3000C00);
    }
    void palette(Address texture,bool large) const {
        low(7,0x8000);
        high(7,0xE3001001);
        high(8,0xFD100000);
        const Word rows=mem.u16(texture+4), stride=mem.u16(texture+2);
        reserve(8,10);
        high(9,0xE8000000);
        reserve(11,11);
        low(10,0x07000000);
        reserve(12,12);
        high(11,loadSync);
        reserve(13,13);
        high(12,0xF0000000);
        low(9,0);
        high(10,0xF5000100);
        low(11,0);
        low(12,large ? palette256 : palette16);
        reserve(14,14);
        command(13,pipeSync);
        low(8,texture+8+stride*rows);
    }
    void renderMode() const {
        reserve(1,3);
        command(0,0xE200001C,0x0F0A4000);
        command(1,0xFCFFFFFF,0xFFFCF279);
        command(2,pipeSync);
    }
};

struct Background {
    Memory mem;
    recomp_context& cpu;
    const Address texture, sp;
    const Word x, width;
    Word format=0, depth=0, wrap=0, tileHeight=0, offset=0;
    Word yStep=0, left=0, sourceS=0, fraction=0;

    static Word rectangleCoord(Word pixel) {
        return int32_t(pixel<<18)<0 ? 0 : (pixel<<2)&0xFFC;
    }
    void loadTile(Word rows) const {
        BackgroundList dl(mem);
        dl.command(0,0xFD100000|format,texture+8+offset-0x80000000);
        const Word mode=mem.u32(sp+0x24);
        dl.low(1,0x07080000|wrap);
        dl.command(2,loadSync);
        dl.high(1,mode);
        dl.high(3,0xF3000000);
        Word count=((mem.u16(texture+2)*rows)>>1)-1;
        dl.reserve(1,4);
        if(count>=2048) count=2047;
        dl.low(3,0x07000000|(count<<12));
        dl.command(4,pipeSync);
        const Word pitch=(mem.u16(texture+2)>>3)&0x1FF;
        dl.low(5,0x00080000|wrap);
        dl.high(6,0xF2000000);
        const Word size=depth==0 ? 0 : depth==1 ? 0x80000 : 0x100000;
        dl.high(5,0xF5000000|size|format|(pitch<<9));
        const Word columns=mem.u16(texture);
        dl.reserve(5,7);
        dl.low(6,(((columns-1)&0x3FF)<<14)|(((rows-1)&0x3FF)<<2));
    }

    void drawTile(Word topOffset,Word rows,int xStep) const {
        BackgroundList dl(mem);
        dl.command(0,pipeSync);
        dl.command(1,0xD7000002,0x80008000);
        dl.command(2,pipeSync);
        const Word top=mem.u32(sp+4)+topOffset;
        dl.reserve(1,4);
        dl.high(3,0xE4000000|mem.u32(sp+0x0C)|rectangleCoord(top+rows));
        const Word start=mem.u32(sp+0x14);
        const Word visibleX=int32_t(left)<0 ? 0 : start&0xFFC;
        dl.low(3,(visibleX<<12)|rectangleCoord(top));
        dl.reserve(5,5);
        dl.high(4,0xE1000000);
        Word s;
        if(int32_t(left)<0) {
            const int adjust=int32_t(left*Word(xStep))>>7;
            const bool inward=xStep<0 ? adjust>=0 : adjust<=0;
            s=(sourceS-(inward ? Word(adjust) : 0))<<16;
        } else s=mem.u32(sp+0x1C);
        dl.low(4,s|((fraction&0x7FF)>>5));
    }

    void scaleTile(Word rows) {
        BackgroundList dl(mem);
        dl.high(0,0xF1000000);
        const Word step=mem.u32(sp+0x6C);
        dl.command(1,pipeSync);
        dl.low(0,(step<<16)|(yStep&0xFFFF));
        offset+=mem.u16(texture+2)*rows;
        dl.reserve(1,2);
    }

    void draw() {
        mem.put32(sp+4,Word(cpu.r6));
        const Word vertical=mem.u32(sp+0x68);
        yStep=mem.u32(sp+0x70);
        BackgroundList start(mem);
        const Word type=mem.u8(texture+6);
        depth=type&15;
        const Word kind=type>>4;
        const bool indexed=kind==0 && depth<2;
        start.begin();
        if(indexed) start.palette(texture,depth==1);
        BackgroundList(mem).renderMode();

        wrap=(mem.u8(texture+7)&15)<<4;
        const Word stride=mem.u16(texture+2);
        if(!stride) { do_break(0x8003B090); return; }
        tileHeight=((indexed ? 2048u : 4096u)/stride)&~1u;
        const float scale=float(int32_t(yStep))/1024.0f;
        const float requested=float(mem.s32(sp+0x60))*scale;
        const Word firstRow=Word(int32_t(vertical)/1024)&~1u;
        offset=firstRow*mem.u16(texture+2);
        Word remaining=Word(TRUNC_W_S(requested));
        cpu.f0.u32l=remaining;
        if(remaining) {
            fraction=vertical&0x7FF;
            format=(kind&7)<<21;
            mem.put32(sp+0x24,0xF5100000|format);
            mem.put32(sp+0x14,x<<2);
            const Word step=mem.u32(sp+0x6C);
            left=Word(int32_t(x<<18)>>16);
            const int signedStep=int16_t(step);
            const Word horizontal=mem.u32(sp+0x64);
            mem.put32(sp+0x0C,rectangleCoord(x+width)<<12);
            sourceS=horizontal<<5;
            mem.put32(sp+0x1C,sourceS<<16);
            Word top=0;
            while(remaining) {
                const Word rows=tileHeight<remaining ? tileHeight : remaining;
                loadTile(rows);
                drawTile(top,rows,signedStep);
                scaleTile(rows);
                if(yStep==1024) {
                    top+=tileHeight-(fraction>>10);
                    fraction=0;
                } else {
                    const Word span=((tileHeight<<10)-(fraction&0x7FF))<<10;
                    const Word height=((span/yStep)+1024)>>10;
                    fraction+=yStep*height;
                    top+=height;
                }
                remaining-=rows;
            }
        }
        BackgroundList finish(mem);
        finish.reserve(1,1);
        const Word restore=data(0x0008FF70);
        finish.command(0,0xDE000000,restore);
        cpu.r2=extend(restore);
        cpu.r3=extend(finish.base);
    }
};
}
}

namespace recovered {
void draw_background_strips(uint8_t* ram,recomp_context* ctx) {
    using namespace player;
    Memory mem{ram,__func__};
    const Address sp=Word(ctx->r29)-0x50;
    ctx->r29=extend(sp);
    const std::array<gpr*,9> saved{&ctx->r16,&ctx->r17,&ctx->r18,&ctx->r19,
                                   &ctx->r20,&ctx->r21,&ctx->r22,&ctx->r23,&ctx->r30};
    for(unsigned i:{4u,0u,5u,8u,7u,6u,3u,2u,1u}) mem.put32(sp+0x28+4*i,Word(*saved[i]));
    Background{mem,*ctx,Word(ctx->r4),sp,Word(ctx->r5),Word(ctx->r7)}.draw();
    for(unsigned i=9;i>0;--i) *saved[i-1]=extend(mem.u32(sp+0x28+4*(i-1)));
    ctx->r29=extend(sp+0x50);
}
} // namespace recovered
