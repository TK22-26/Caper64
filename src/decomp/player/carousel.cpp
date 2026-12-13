#include "inventory.hpp"

namespace recovered {
using namespace player;
namespace inv = inventory;
namespace {
constexpr Address menuMode = revision(0x80094D60,0x80094DC0);
constexpr Address menuFocus = revision(0x80094D74,0x80094DD4);
constexpr Address menuTurn = revision(0x80094D78,0x80094DD8);

constexpr Word slotBytes = 12;
struct Slot {
    Memory mem;
    Address row;
    void identify(Word index,Address name) const {
        mem.put32(row,index);
        mem.put32(row+4,name);
    }
    Address model() const { return mem.u32(row+8); }

    void fit(Address item) const {
        const Word radius = mem.u32(item+actor::size);
        if(!radius || (radius>=36 && radius<=110)) return;
        const Word normalized = (radius<36 ? 36u : 110u)*4096;
        const auto scale = [&](Word offset,Word value) {
            mem.put32(mem.u32(item+actor::state)+offset,value);
        };
        scale(0x78,normalized/radius);
        scale(0x7C,normalized/mem.u32(model()+actor::size));
        scale(0x80,normalized/mem.u32(model()+actor::size));
    }

    Word arrange(Word index,Word focus) const {
        const Address item = model();
        mem.put32(item+actor::angles,300);
        mem.put32(model()+actor::position+4,75);
        mem.put32(model()+actor::position+8,-510u);
        mem.put32(mem.u32(item+actor::state)+0x68,150);
        const Word offset = index-focus;
        Word angle = offset<<10;
        if(offset+1<3) {
            angle = -angle;
            mem.put32(model()+actor::heading,angle);
            mem.put32(model()+0x40,0);
        }
        mem.put32(model()+actor::transformValid,0);
        return angle;
    }
};

void buildSlots(const Frame& frame) {
    const auto mem = frame.mem;
    Word offset = 0;
    for(int i=0; i<mem.s32(inv::count); ++i) {
        if((mem.u8(mem.u32(inv::flags)+i)&15)!=1) continue;
        const Address key = mem.u32(inv::names)+16*i;
        Slot row{mem,mem.u32(inv::menuData)+offset};
        row.identify(Word(i),key);
        const Address model = frame.call(0x80048308,{key});
        row.row = mem.u32(inv::menuData)+offset;
        frame.cpu.r5 = extend(row.row);
        mem.put32(row.row+8,model);
        row.fit(model);
        const Slot original{mem,mem.u32(inv::menuData)+offset};
        mem.put32(original.model()+0x40,1);
        offset += slotBytes;
    }

    int length = mem.s32(inv::menuCount);
    if(length<=0) return;
    const Word selected = mem.u32(inv::selected);
    const Word recent = mem.u32(inv::lastAdded);
    const Address rows = mem.u32(inv::menuData);
    for(int i=0; i<length; ++i)
        if(mem.u32(rows+i*slotBytes)==(selected==-1u ? recent : selected))
            mem.put32(menuFocus,Word(i));

    length = mem.s32(inv::menuCount);
    if(length<=0) return;
    const Word focus = mem.u32(menuFocus);
    const Address table = mem.u32(inv::menuData);
    for(int i=0; i<length; ++i) {
        const Slot slot{mem,table+i*slotBytes};
        frame.cpu.r3 = extend(slot.arrange(Word(i),focus));
    }
}
} // namespace

void build_inventory_carousel(uint8_t* ram,recomp_context* ctx) {
    const int total = Memory{ram,__func__}.s32(inv::count);
    Frame frame(ram,ctx,__func__,0x60,0x48,{Frame::s0,Frame::s1,Frame::ra,Frame::s4,Frame::s3,Frame::s2});
    const auto mem = frame.mem;
    for(Address at : {menuMode,menuTurn,menuFocus,inv::menuCount}) mem.put32(at,0);
    if(total>0) {
        const Address states = mem.u32(inv::flags);
        ctx->r5 = 1;
        for(int i=0; i<total; ++i)
            if((mem.u8(states+i)&15)==1)
                mem.put32(inv::menuCount,mem.u32(inv::menuCount)+1);
        ctx->r3 = extend(states+total);
    }

    bool built = false;
    if(const auto items = mem.u32(inv::menuCount)) {
        const Address rows = frame.call(0x80054CAC,{items*slotBytes});
        mem.put32(inv::menuData,rows);
        if(rows) {
            buildSlots(frame);
            built = true;
        }
    }
    // The inventory view matrices are installed even if there is no item.
    frame.call(entry::project,{682,5461,200,590,480,240,0,0,revision(0x80094CA0,0x80094D00)});
    frame.call(revision(0x80055AE0,0x80055B30),{revision(0x80094D20,0x80094D80)});
    ctx->r2 = built;
}
} // namespace recovered
