#include "inventory.hpp"

namespace recovered {
using namespace player;
namespace inv = inventory;

void draw_inventory_caption(uint8_t* ram,recomp_context* ctx) {
    const Word count = Memory{ram,__func__}.u32(inv::menuCount);
    Frame frame(ram,ctx,__func__,0x50,0x40,{Frame::ra,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    const Address textRect = frame.sp+0x30;
    const Address border = frame.sp+0x38;
    constexpr Address font = revision(0x800856A4,0x80085704);
    mem.put16(textRect,100);
    mem.put16(textRect+2,180);
    mem.put16(textRect+4,280);

    Address caption = revision(0x800934D4,0x80093534);
    Word width = 280;
    if(count) {
        const Word focus = mem.u32(revision(0x80094D74,0x80094DD4));
        const Address strings = mem.u32(revision(0x800B33EC,0x800B344C));
        const Address row = mem.u32(inv::menuData)+12*focus;
        ctx->r3 = extend(row);
        caption = frame.call(0x80042608,{strings,mem.u32(row+4)});
        if(!caption) return;
        width = Word(mem.s16(textRect+4));
    }
    ctx->r16 = extend(caption);
    ctx->r17 = extend(font);
    const Word height = frame.call(0x8003E76C,{font,caption,width});
    const Word x = mem.u16(textRect), y = mem.u16(textRect+2), span = mem.u16(textRect+4);
    mem.put16(textRect+6,uint16_t(height));
    mem.put16(border+6,uint16_t(height+8));
    mem.put16(border,uint16_t(x-4));
    mem.put16(border+2,uint16_t(y-4));
    mem.put16(border+4,uint16_t(span+8));
    ctx->r3 = extend(x-4);
    frame.call(revision(0x80062A64,0x80062AB4),{border,0,0,112,160});

    // Draw the backing panel even during a turn. Its text appears when
    // the incoming model has stopped moving.
    ctx->r2 = extend(mem.u32(revision(0x80094D78,0x80094DD8)));
    if(ctx->r2) return;
    const Word top = Word(mem.s16(textRect+2));
    const Word baseline = top+mem.u32(font+4);
    const Word left = Word(mem.s16(textRect));
    const Word boxWidth = Word(mem.s16(textRect+4));
    ctx->r3 = extend(boxWidth);
    frame.call(0x8003EAF8,{font,caption,1,left,baseline,boxWidth,textRect,196,196,196,255});
}

void has_inventory_items(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    Address cursor = mem.u32(inv::flags);
    const Address end = cursor+mem.u32(inv::count);
    bool held = false;
    while(!held && int32_t(cursor)<int32_t(end))
        held = (mem.u8(cursor++)&15)==1;
    ctx->r2 = held;
    ctx->r3 = extend(cursor);
}

namespace {
constexpr Address queue = revision(0x800C0768,0x800C07C8);
constexpr Address displayHead = revision(0x800C0264,0x800C02C4);
constexpr Address closeRequested = revision(0x80094D60,0x80094DC0);
constexpr Address projection = revision(0x80094CA0,0x80094D00);
constexpr Address view = revision(0x80094D20,0x80094D80);
constexpr Address lights = revision(0x800849E8,0x80084A48);
constexpr Address receive = revision(0x800766D0,0x80076720);

void emitCommand(Memory mem, Word opcode, Word operand) {
    const Address command = mem.u32(displayHead);
    mem.put32(displayHead,command+8);
    mem.put32(command,opcode);
    mem.put32(command+4,operand);
}

void renderInventory(const Frame& frame) {
    frame.call(revision(0x80060D4C,0x80060D9C),{projection,1});
    frame.call(0x8003CF5C,{1});
    constexpr Word fog = 0x64009D00;
    emitCommand(frame.mem,0xDB080000,fog);
    frame.call(revision(0x80062CDC,0x80062D2C),{projection,1,1,fog});
    frame.call(revision(0x800633C4,0x80063414),{lights,lights+8,2});
    emitCommand(frame.mem,0xFB000000,0xE0E0E0FF);
    frame.call(revision(0x800628D0,0x80062920),{0,0,480,240,0,0,96,128});
    frame.call(revision(0x8005BD20,0x8005BD70),{view});
    frame.call(revision(0x8005CAA0,0x8005CAF0));
    frame.call(revision(0x8005CD9C,0x8005CDEC));
    frame.call(revision(0x8005C02C,0x8005C07C));
    frame.call(0x80048E14);
    frame.call(revision(0x80061284,0x800612D4),{queue});
}
} // namespace

void inventory_screen(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x48,0x28,{Frame::s3,Frame::s0,Frame::ra,Frame::s6,
                                         Frame::s5,Frame::s4,Frame::s2,Frame::s1});
    const Address message = frame.sp+0x20;
    const Word items = frame.call(0x80048464,{world::pad,world::previousButtons});
    frame.call(entry::playSound,{0,items ? 0xCDu : 0xD2u,0,4096});
    while(frame.call(receive,{queue,message,0})==-1u) {}
    pollPad(frame);

    Word ticks = 0, pending = 0;
    bool closing = frame.mem.u32(closeRequested)!=0;
    if(!closing) {
        do {
            frame.call(receive,{queue,message,1});
            const auto type = frame.mem.s16(frame.mem.u32(message));
            switch(type) {
            case 1: // Retrace. Sample input every second tick, including while frames are queued.
                if(frame.mem.u32(closeRequested)) {
                    ++ticks;
                    closing = true;
                    continue;
                }
                if(ticks++ & 1) {
                    pollPad(frame);
                    frame.call(0x80048820,{world::pad,world::previousButtons});
                    if(pending<2) {
                        ++pending;
                        renderInventory(frame);
                    }
                }
                break;
            case 2: --pending; break;
            case 3: pending+=3; break;
            default: break;
            }
            closing = frame.mem.u32(closeRequested)!=0;
        } while(!closing || pending);
        ctx->r4 = extend(queue);
    }
    ctx->r3 = 0;
    frame.call(0x80048424);
}
} // namespace recovered
