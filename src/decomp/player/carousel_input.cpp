#include "inventory.hpp"

namespace recovered {
using namespace player;
namespace inv = inventory;
namespace {
constexpr Address menuMode = revision(0x80094D60,0x80094DC0);
constexpr Address stepAngle = revision(0x80094D6C,0x80094DCC);
constexpr Address stepsLeft = revision(0x80094D70,0x80094DD0);
constexpr Address menuFocus = revision(0x80094D74,0x80094DD4);
constexpr Address menuTurn = revision(0x80094D78,0x80094DD8);
constexpr Address menuActor = revision(0x800B3228,0x800B3288);

struct Carousel {
    const Frame& frame;
    Memory mem;
    Address current, previous;

    void sound(bool accept) const {
        frame.call(entry::playSound,{0,accept ? 0xD1u : 0xD2u,0,4096});
    }
    bool pressed(Word buttons,Word bit) const {
        return (buttons&bit) && !(mem.u16(previous)&bit);
    }
    bool pressed(Word bit) const { return pressed(mem.u16(current),bit); }

    void close() const {
        mem.put32(menuMode,1);
        sound(false);
    }
    void choose() const {
        const Word active = mem.u32(inv::selected);
        const Word focus = mem.u32(menuFocus);
        const Word item = mem.u32(mem.u32(inv::menuData)+focus*12);
        const bool equip = active==-1u || item!=active;
        mem.put32(inv::selected,equip ? item : -1u);
        sound(equip);
    }

    // A quarter-turn is eight steps of 128 engine angle units. An item
    // two slots ahead starts behind the display, facing away from the viewer.
    void startTurn(int direction) const {
        sound(true);
        const Word index = mem.u32(menuFocus);
        const Address row = mem.u32(inv::menuData)+12*index;
        const Word entering = index+Word(2*direction);
        const bool show = direction<0 ? int32_t(entering)>=0 : int32_t(entering)<mem.s32(inv::menuCount);
        mem.put32(mem.u32(row+8)+0x40,0);
        const Address item = mem.u32(row+8);
        mem.put32(stepAngle,Word(128*direction));
        mem.put32(stepsLeft,8);
        mem.put32(menuTurn,1);
        mem.put32(item+actor::transformValid,0);
        if(show) {
            const Address handle = row+8+Word(24*direction);
            mem.put32(mem.u32(handle)+0x40,0);
            mem.put32(mem.u32(handle)+actor::heading,Word(-2048*direction));
            mem.put32(mem.u32(handle)+actor::transformValid,0);
        }
        mem.put32(menuFocus,mem.u32(menuFocus)+Word(direction));
    }

    void handleInput() const {
        constexpr Word z = 0x2000, r = 0x10, a = 0x8000, b = 0x4000;
        const Word buttons = mem.u16(current);
        frame.cpu.r3 = buttons;
        if(pressed(buttons,z) || pressed(buttons,r)) {
            close();
            return;
        }
        if(mem.u32(menuTurn)) return;
        if(mem.u32(inv::menuCount) && pressed(a)) {
            choose();
            return;
        }
        if(pressed(b)) {
            close();
            return;
        }
        if(!mem.u32(inv::menuCount)) return;
        if((mem.s8(current+2)<-40 && mem.s8(previous+2)>=-39) || pressed(0x200)) {
            if(mem.s32(menuFocus)>0) startTurn(-1);
            return;
        }
        if(!mem.u32(inv::menuCount)) return;
        if((mem.s8(current+2)>40 && mem.s8(previous+2)<40) || pressed(0x100)) {
            const Word last = mem.u32(inv::menuCount)-1;
            if(mem.s32(menuFocus)<int32_t(last)) startTurn(1);
        }
    }

    void turnNeighbor(Word index) const {
        const Address handle = mem.u32(inv::menuData)+12*index+8;
        const Address item = mem.u32(handle);
        const Word step = mem.u32(stepAngle);
        mem.put32(item+actor::heading,mem.u32(item+actor::heading)+step);
        mem.put32(mem.u32(handle)+actor::transformValid,0);
    }

    void animate() const {
        if(!mem.u32(stepsLeft)) {
            const Word count = mem.u32(inv::menuCount);
            frame.cpu.r3 = extend(count);
            if(count) {
                Word index = mem.u32(menuFocus);
                if(int32_t(index+2)<int32_t(count)) {
                    const Address row = mem.u32(inv::menuData)+12*index;
                    mem.put32(mem.u32(row+32)+0x40,1);
                    index = mem.u32(menuFocus);
                }
                if(int32_t(index-2)>=0) {
                    const Address row = mem.u32(inv::menuData)+12*index;
                    mem.put32(mem.u32(row-16)+0x40,1);
                }
            }
            mem.put32(menuTurn,0);
            frame.cpu.r2 = 0;
            return;
        }

        Word index = mem.u32(menuFocus);
        const Address row = mem.u32(inv::menuData)+12*index;
        const Address center = mem.u32(row+8);
        const Word step = mem.u32(stepAngle);
        mem.put32(center+actor::heading,mem.u32(center+actor::heading)+step);
        const int count = mem.s32(inv::menuCount);
        mem.put32(mem.u32(row+8)+actor::transformValid,0);
        if(int32_t(index+2)<count) {
            const Address entering = mem.u32(row+32);
            mem.put32(entering+actor::heading,mem.u32(entering+actor::heading)+step);
            mem.put32(mem.u32(row+32)+actor::transformValid,0);
        }
        index = mem.u32(menuFocus);
        if(int32_t(index-2)>=0) {
            turnNeighbor(index-2);
            index = mem.u32(menuFocus);
        }
        if(int32_t(index-1)>=0) turnNeighbor(index-1);
        index = mem.u32(menuFocus);
        const int total = mem.s32(inv::menuCount);
        frame.cpu.r3 = extend(Word(total));
        if(int32_t(index+1)<total) turnNeighbor(index+1);
        const Word left = mem.u32(stepsLeft)-1;
        mem.put32(stepsLeft,left);
        frame.cpu.r2 = extend(left);
    }
    void spinModels() const {
        const int total = mem.s32(inv::menuCount);
        if(total<=0) return;
        Address row = mem.u32(inv::menuData);
        for(int i=0; i<total; ++i,row+=12) {
            const Address pivot = mem.u32(mem.u32(row+8)+actor::state);
            mem.put32(pivot+0x70,mem.u32(pivot+0x70)-80);
            mem.put32(mem.u32(row+8)+actor::transformValid,0);
            frame.cpu.r3 = extend(pivot);
        }
        frame.cpu.r2 = 0;
    }
};
} // namespace

void update_inventory_carousel(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s1,Frame::s0,Frame::ra});
    const Carousel carousel{frame,frame.mem,Word(ctx->r4),Word(ctx->r5)};
    ctx->r16 = extend(carousel.previous);
    ctx->r17 = extend(carousel.current);
    frame.call(revision(0x8005B4F0,0x8005B540),{frame.mem.u32(menuActor)});
    carousel.handleInput();
    ctx->r2 = 1;
    if(frame.mem.u32(menuTurn)==1) carousel.animate();
    carousel.spinModels();
}
} // namespace recovered
