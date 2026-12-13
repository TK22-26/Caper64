#include "inventory.hpp"

namespace recovered {
using namespace player;
namespace inv = inventory;
namespace {
bool matchesName(const Frame& frame,Address name,Word index) {
    const Address record = frame.mem.u32(inv::names)+index*16;
    return frame.call(inv::compareNames,{name,record})==0;
}

// The comparison helper may yield to the guest. Re-read both the table base
// and count for each probe. A failed lookup must leave selection unchanged.
int lookupItem(const Frame& frame,Address name) {
    for(int i=0; i<frame.mem.s32(inv::count); ++i)
        if(matchesName(frame,name,Word(i))) return i;
    return -1;
}

void changeItem(uint8_t* ram,recomp_context* ctx,const char* name,inv::Status next) {
    Frame frame(ram,ctx,name,0x28,0x10,{Frame::s3,Frame::s2,Frame::s1,Frame::s0,Frame::ra});
    const auto mem = frame.mem;
    const int found = lookupItem(frame,Word(ctx->r4));
    if(found<0) {
        ctx->r2 = 0;
        return;
    }
    const Word index = Word(found);
    if(next!=inv::Status::held) {
        if(mem.u32(inv::selected)==index) mem.put32(inv::selected,-1u);
        if(mem.u32(inv::lastAdded)==index) mem.put32(inv::lastAdded,-1u);
    }
    const Address flag = mem.u32(inv::flags)+index;
    if(next==inv::Status::spent) mem.put32(inv::lastSpent,index);
    const auto value = uint8_t((mem.u8(flag)&0xF0)|Word(next));
    mem.put8(flag,value);
    if(next==inv::Status::held) mem.put32(inv::lastAdded,index);
    ctx->r2 = value;
    ctx->r3 = extend(flag);
}

void itemTest(uint8_t* ram,recomp_context* ctx,const char* name,inv::Status expected) {
    Frame frame(ram,ctx,name,0x28,0x10,{Frame::s3,Frame::s2,Frame::s1,Frame::s4,Frame::s0,Frame::ra});
    const int index = lookupItem(frame,Word(ctx->r4));
    if(expected!=inv::Status::absent) ctx->r3 = Word(expected);
    ctx->r2 = index>=0 && (frame.mem.u8(frame.mem.u32(inv::flags)+Word(index))&0xF)==Word(expected);
}

void releaseTables(uint8_t* ram,recomp_context* ctx,const char* name,bool resetCount) {
    Frame frame(ram,ctx,name,0x18,0x10,{Frame::ra});
    inv::freePointer(frame,inv::flags);
    inv::freePointer(frame,inv::savedFlags);
    if(resetCount) frame.mem.put32(inv::count,0);
}

void copyInventory(uint8_t* ram,recomp_context* ctx,const char* name,bool restore) {
    Memory mem{ram,name};
    const Word index = mem.u32(restore ? inv::savedIndex : inv::selected);
    const Word size = mem.u32(restore ? inv::savedCount : inv::count);
    const Address live = mem.u32(inv::flags);
    Frame frame(ram,ctx,name,0x18,0x10,{Frame::ra});
    mem.put32(restore ? inv::selected : inv::savedIndex,index);
    mem.put32(restore ? inv::count : inv::savedCount,size);
    ctx->r2 = extend(index);
    if(live) {
        const Address snapshot = mem.u32(inv::savedFlags);
        frame.call(inv::copyBytes,{restore ? snapshot : live,restore ? live : snapshot,size});
    }
}
} // namespace

void save_inventory_snapshot(uint8_t* ram,recomp_context* ctx) {
    copyInventory(ram,ctx,__func__,false);
}
void restore_inventory_snapshot(uint8_t* ram,recomp_context* ctx) {
    copyInventory(ram,ctx,__func__,true);
}

void selected_item_matches(uint8_t* ram,recomp_context* ctx) {
    const int index = Memory{ram,__func__}.s32(inv::selected);
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    ctx->r2 = index>=0 && matchesName(frame,Word(ctx->r4),Word(index));
}
void grant_item(uint8_t* ram,recomp_context* ctx) {
    changeItem(ram,ctx,__func__,inv::Status::held);
}
void consume_item(uint8_t* ram,recomp_context* ctx) {
    changeItem(ram,ctx,__func__,inv::Status::spent);
}
void reset_item(uint8_t* ram,recomp_context* ctx) {
    changeItem(ram,ctx,__func__,inv::Status::absent);
}
void item_held(uint8_t* ram,recomp_context* ctx) {
    itemTest(ram,ctx,__func__,inv::Status::held);
}
void item_absent(uint8_t* ram,recomp_context* ctx) {
    itemTest(ram,ctx,__func__,inv::Status::absent);
}
void item_spent(uint8_t* ram,recomp_context* ctx) {
    itemTest(ram,ctx,__func__,inv::Status::spent);
}
void release_inventory_buffers(uint8_t* ram,recomp_context* ctx) {
    releaseTables(ram,ctx,__func__,false);
}
void clear_inventory(uint8_t* ram,recomp_context* ctx) {
    releaseTables(ram,ctx,__func__,true);
}

void load_inventory(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s1,Frame::s0,Frame::ra});
    const auto mem = frame.mem;
    const Word size = Word(ctx->r4);
    const Address names = Word(ctx->r5);
    const Address initial = Word(ctx->r6);
    ctx->r16 = extend(initial);
    ctx->r17 = extend(names);
    mem.put32(inv::count,size);
    const Address live = frame.call(inv::allocate);
    mem.put32(inv::flags,live);
    if(!live) return;
    const Address backup = frame.call(inv::allocate,{mem.u32(inv::count)});
    mem.put32(inv::savedFlags,backup);
    if(!backup) {
        // The original frees the first allocation but leaves its global value
        // unchanged on this error path. The caller owns subsequent cleanup.
        frame.call(inv::release,{mem.u32(inv::flags)});
        ctx->r2 = 0;
        return;
    }

    for(Address slot : {inv::flags,inv::savedFlags})
        frame.call(inv::copyBytes,{initial,mem.u32(slot),mem.u32(inv::count)});
    mem.put32(inv::names,names);
    ctx->r2 = 1;
}

void initialize_inventory(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    mem.put32(inv::selected,-1u);
    mem.put32(inv::lastAdded,-1u);
    mem.put32(inv::lastSpent,-1u);
    mem.put32(inv::count,0);
    mem.put32(inv::flags,0);
    ctx->r2 = 1;
}
} // namespace recovered
