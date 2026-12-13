#include "hud.hpp"

namespace recovered {
using namespace player;
namespace {
constexpr Address font = revision(0x800856A4,0x80085704);
constexpr Address message = revision(0x800BB490,0x800BB4F0);
constexpr Address lineTable = revision(0x800BB498,0x800BB4F8);
constexpr Address lineCount = revision(0x800C0208,0x800C0268);
constexpr Address boxWidth = revision(0x800B2F98,0x800B2FF8);
constexpr Address boxHeight = revision(0x800BFB30,0x800BFB90);
constexpr Address padding = revision(0x800BAFBC,0x800BB01C);
constexpr Address boxX = revision(0x800BFAC4,0x800BFB24);
constexpr Address boxY = revision(0x800BAF7C,0x800BAFDC);
constexpr Address timed = revision(0x800BB468,0x800BB4C8);
constexpr Address scaleX = revision(0x800BFB14,0x800BFB74);
constexpr Address scaleY = revision(0x800BB97C,0x800BB9DC);
constexpr Address artName = revision(0x80093028,0x80093088);
constexpr Address boxTop = revision(0x800BAF78,0x800BAFD8);
constexpr Address boxMiddle = revision(0x800BAF1C,0x800BAF7C);
constexpr Address boxBottom = revision(0x800C0658,0x800C06B8);
constexpr Address findTexture = revision(0x8005FBC8,0x8005FC18);

void wrapDialogue(const Frame& frame,Word remaining) {
    const auto mem = frame.mem;
    Address row = lineTable;
    Word offset = 0;
    while(remaining) {
        const Word skip = frame.call(0x8003E728,{mem.u32(message)+offset,remaining});
        remaining -= skip;
        offset += skip;
        const Address text = mem.u32(message)+offset;
        const Word border = mem.u32(padding)*2;
        const Word usable = (mem.u32(boxWidth)-border)&0xFFFF;
        const Word length = frame.call(0x8003E620,{font,text,remaining,usable});
        mem.put32(row,offset);
        mem.put32(row+4,length);
        row += 8;
        mem.put32(lineCount,mem.u32(lineCount)+1);
        remaining -= length;
        offset += length;
    }
}

// Match the separate single-precision divides, including the reciprocal
// before multiplication. Combining them changes texel steps at boundaries.
void fitDialogue(const Frame& frame,Word capacity) {
    const auto mem = frame.mem;
    const float horizontal = float(mem.s32(boxWidth))/60.0f;
    const Word extraX = Word(TRUNC_W_S(horizontal+horizontal));
    const Word stepX = Word(TRUNC_W_S((1.0f/horizontal)*1024.0f));

    const Address edge = mem.u32(boxTop);
    const Word content = mem.u32(boxHeight);
    const Word rim = mem.u16(edge+4);
    const Word height = content+rim+rim/2;
    const float vertical = float(int32_t(height))/55.0f;
    const Word extraY = Word(TRUNC_W_S(vertical+vertical));
    const Word stepY = Word(TRUNC_W_S((1.0f/vertical)*1024.0f));
    const Word x = mem.u32(boxX);
    mem.put32(boxHeight,height);
    mem.put32(boxX,x-extraX);
    mem.put32(scaleX,stepX);
    const Word y = mem.u32(boxY);
    const Word automatic = mem.u32(timed);
    mem.put32(boxY,y-extraY);
    mem.put32(scaleY,stepY);

    frame.cpu.r3 = extend(extraY);
    frame.cpu.f0.u32l = stepY;
    frame.cpu.r2 = extend(capacity*4);
    if(automatic) {
        const Word duration = 30+20*capacity;
        mem.put32(revision(0x800B3230,0x800B3290),duration);
        frame.cpu.r2 = extend(duration);
    }
}
} // namespace

void prepare_dialogue_box(uint8_t* ram,recomp_context* ctx) {
    const Address text = Memory{ram,__func__}.u32(message);
    Frame frame(ram,ctx,__func__,0x28,0x10,{Frame::ra,Frame::s3,Frame::s2,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    const Word bytes = frame.call(revision(0x80076480,0x800764D0),{text});
    const Word x = mem.u32(boxX), y = mem.u32(boxY);
    mem.put32(lineCount,0);
    mem.put32(revision(0x800B3808,0x800B3868),x);
    mem.put32(revision(0x800BB958,0x800BB9B8),y);
    wrapDialogue(frame,bytes);

    const Address top = frame.call(findTexture,{mem.u32(world::archive),artName});
    const Address second = mem.u32(world::archive);
    mem.put32(boxTop,top);
    const Address middle = frame.call(findTexture,{second,artName+12});
    const Address third = mem.u32(world::archive);
    mem.put32(boxMiddle,middle);
    const Address bottom = frame.call(findTexture,{third,artName+24});

    const Word border = mem.u32(padding)*2;
    const Word height = mem.u32(boxHeight);
    const Word lineHeight = mem.u32(font+4)+mem.u32(font+8);
    if(!lineHeight) { do_break(0x8003BFA8); return; }
    const Word capacity = (height-border)/lineHeight;
    const Word lines = mem.u32(lineCount);
    mem.put32(boxBottom,bottom);
    mem.put32(revision(0x800C0DB4,0x800C0E14),0);
    mem.put32(revision(0x800C2B78,0x800C2BD8),height);
    mem.put32(revision(0x800BB974,0x800BB9D4),capacity);
    if(int32_t(capacity)>=int32_t(lines)) mem.put32(boxHeight,lines*lineHeight+border);
    fitDialogue(frame,capacity);
}

namespace player::hud {
namespace {
constexpr Address originalX = data(0x800B3808);
constexpr Address originalY = data(0x800BB958);
constexpr Address originalHeight = data(0x800C2B78);
constexpr Address firstLine = data(0x800C0DB4);
constexpr Address rowsPerPage = data(0x800BB974);

struct Page {
    Word total, first, capacity, visible;
    explicit Page(Memory mem)
        : total(mem.u32(lineCount)), first(mem.u32(firstLine)),
          capacity(mem.u32(rowsPerPage)), visible(total-first) {
        if(int32_t(capacity)<int32_t(visible)) visible = capacity;
    }
    bool more() const { return int32_t(first+visible)<int32_t(total); }
};

Tint lettering(Memory mem) {
    return {mem.u8(data(0x800B7908)),mem.u8(data(0x800C0B41)),
            mem.u8(data(0x800B5811)),mem.u8(data(0x800B5810))};
}

void resizePage(Memory mem,const Page& page) {
    const auto contentHeight = [=](Word rows) {
        const Word lineHeight = mem.u32(font+4)+mem.u32(font+8);
        return rows*lineHeight+2*mem.u32(padding);
    };
    Word content, border;
    if(!page.more()) {
        content = contentHeight(page.visible);
        border = mem.u16(mem.u32(boxTop)+4);
        mem.put32(boxHeight,content);
    } else {
        mem.put32(boxHeight,mem.u32(originalHeight));
        if(int32_t(page.capacity)>=int32_t(page.total))
            mem.put32(boxHeight,contentHeight(page.total));
        border = mem.u16(mem.u32(boxTop)+4);
        content = mem.u32(boxHeight);
    }
    mem.put32(boxHeight,content+border+border/4);
}

void drawBackground(const Frame& frame) {
    const auto mem = frame.mem;
    resizePage(mem,Page(mem));
    const float scale = float(mem.s32(boxHeight))/55.0f;
    const Word extra = Word(TRUNC_W_S(scale+scale));
    const Word step = Word(TRUNC_W_S((1.0f/scale)*1024.0f));
    const Address image = mem.u32(boxBottom);
    const Word y = mem.u32(originalY)-extra;
    const Word x = mem.u32(boxX), dx = mem.u32(scaleX);
    const Tint colors{mem.u8(data(0x800BB698)),mem.u8(data(0x800BB044)),
                      mem.u8(data(0x800B2F94)),mem.u8(data(0x800BB090))};
    mem.put32(boxY,y);
    mem.put32(scaleY,step);
    frame.cpu.f0.u32l = step;
    sprite(frame,image,x,y,colors,1,1,dx,step);

    const Address portrait = mem.u32(data(0x800BB984));
    if(portrait)
        sprite(frame,portrait,mem.u32(data(0x800BFB38)),mem.u32(data(0x800B2F6C)),
               {255,255,255,255});
}

void drawPagePrompt(const Frame& frame,const Page& page) {
    const auto mem = frame.mem;
    const Address mark = mem.u32(page.more() ? boxTop : boxMiddle);
    const Tint tint = lettering(mem);
    const Word space = mem.u32(boxWidth)-mem.u16(mark);
    const Word h = mem.u16(mark+4);
    const Word x = mem.u32(originalX)+Word(int32_t(space)/2);
    const Word y = mem.u32(originalY)+mem.u32(boxHeight)-h-h/8;
    sprite(frame,mark,x,y,tint);
}
} // namespace

void drawDialoguePage(const Frame& frame) {
    const auto mem = frame.mem;
    drawBackground(frame);
    // Re-read page bounds after the sprite calls. The text table stores
    // offsets into the active message so no string copy is needed.
    const Page page(mem);
    drawPagePrompt(frame,page);
    const Word top = mem.u32(originalY), margin = mem.u32(padding), ascent = mem.u32(font+4);
    Word y = top+margin+ascent;
    frame.cpu.r2 = extend(top+margin);
    frame.cpu.r3 = extend(ascent);
    for(int32_t row=0; row<int32_t(page.visible); ++row) {
        const Address entry = lineTable+8*(Word(row)+mem.u32(firstLine));
        const Word x = mem.u32(originalX), inset = mem.u32(padding);
        const Tint tint = lettering(mem);
        const Word offset = mem.u32(entry);
        const Word width = mem.u32(boxWidth)-2*inset, height = mem.u32(boxHeight)-2*inset;
        const Word align = mem.u32(data(0x800BFB2C));
        const Address text = mem.u32(message)+offset;
        frame.call(0x8003EBBC,{font,text,mem.u32(entry+4),align,x+inset,y,width,height,
                               tint.red,tint.green,tint.blue,tint.alpha});
        const Word up = mem.u32(font+4), down = mem.u32(font+8);
        y += up+down;
        frame.cpu.r2 = Word(row+1)<page.visible;
        frame.cpu.r3 = extend(down);
    }
}

void drawHint(const Frame& frame) {
    const auto mem = frame.mem;
    const Address bank = mem.u32(data(0x800B3224)), key = mem.u32(data(0x800B5818));
    const Address clip = frame.sp+0x40, background = frame.sp+0x48;
    mem.put16(clip,70);
    mem.put16(clip+2,145);
    mem.put16(clip+4,340);
    const Address hint = frame.call(0x80042608,{bank,key});
    if(!hint) return;

    const Word h = frame.call(0x8003E76C,{font,hint,Word(mem.s16(clip+4))});
    const Word x = mem.u16(clip), y = mem.u16(clip+2), w = mem.u16(clip+4);
    mem.put16(clip+6,uint16_t(h));
    mem.put16(background+6,uint16_t(h+8));
    mem.put16(background,uint16_t(x-4));
    mem.put16(background+2,uint16_t(y-4));
    mem.put16(background+4,uint16_t(w+8));
    frame.call(fillRectangle,{background,0,0,112,160});

    const Word baseline = Word(mem.s16(clip+2))+mem.u32(font+4);
    const Word left = Word(mem.s16(clip)), width = Word(mem.s16(clip+4));
    frame.cpu.r3 = extend(width);
    frame.call(0x8003EAF8,{font,hint,1,left,baseline,width,clip,196,196,196,255});
}
namespace {
constexpr Address screenMode = data(0x800BAFB4);
constexpr Address pageDelay = data(0x800B3230);

void cancelPlayback(Memory mem) {
    constexpr Word fadeLength = 12;
    mem.put32(timed,0);
    mem.put32(data(0x800BFD48),1);
    mem.put32(data(0x800BB054),0);
    mem.put32(data(0x800BFB28),1);
    mem.put32(data(0x800BBAAC),1);
    mem.put32(data(0x800BB088),1);
    mem.put32(data(0x800B2DE4),fadeLength);
    for(Address channel:{data(0x800BFB08),data(0x800BB10C),data(0x800C0B42),data(0x800BAF80)})
        mem.put8(channel,0);
    mem.put32(data(0x800B2F64),0);
    mem.put32(data(0x800BB038),(255u<<16)/fadeLength);
}

void advancePage(const Frame& frame,const Page& page) {
    const Word next = page.first+page.capacity;
    frame.mem.put32(firstLine,next);
    if(int32_t(next)>=int32_t(page.total)) frame.mem.put32(firstLine,page.total-1);
    frame.cpu.r2=extend(page.total-1);
}

void tickDialogue(const Frame& frame,Address pad,Address previous) {
    const auto mem = frame.mem;
    auto& cpu = frame.cpu;
    if(mem.u32(timed) && (mem.u16(pad)&0x1000) && !(mem.u16(previous)&0x1000))
        cancelPlayback(mem);
    const Word mode = mem.u32(screenMode);
    cpu.r3 = extend(mode);
    if(mode!=3) {
        cpu.r2 = mode==1 ? 1 : mode==0 ? 2 : 3;
        return;
    }
    if(mem.u32(timed)) {
        const Word delay = mem.u32(pageDelay)-1;
        mem.put32(pageDelay,delay);
        cpu.r2=extend(delay);
        if(delay) return;
        const Page page(mem);
        cpu.r3=extend(page.visible);
        mem.put32(pageDelay,15+20*page.visible);
        if(page.more()) advancePage(frame,page);
        else {
            mem.put32(screenMode,0);
            cpu.r2=extend(page.first+page.capacity);
        }
        return;
    }

    const Page page(mem);
    cpu.r3=extend(page.visible);
    if((mem.u16(pad)&0x8000) && !(mem.u16(previous)&0x8000)) {
        if(page.more()) advancePage(frame,page);
        else {
            // Consume the A edge when dismissing the final page so it cannot
            // activate another nearby object during the same update.
            const auto buttons=mem.u16(pad);
            mem.put32(screenMode,0);
            mem.put16(previous,buttons);
        }
    }
    cpu.r2 = mem.u16(pad)&0x4000;
    if(!cpu.r2) return;
    cpu.r2 = mem.u16(previous)&0x4000;
    if(cpu.r2) return;
    const Word current=mem.u32(firstLine), lines=mem.u32(rowsPerPage);
    const Word prior=current-lines;
    mem.put32(firstLine,prior);
    if(int32_t(prior)<0) mem.put32(firstLine,0);
    cpu.r2=extend(prior);
    cpu.r3=extend(lines);
}
} // namespace
} // namespace player::hud

void update_dialogue_input(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::s1,Frame::ra});
    const Address pad=Word(ctx->r4), previous=Word(ctx->r5);
    frame.call(0x80042970);
    player::hud::tickDialogue(frame,pad,previous);
}
} // namespace recovered
