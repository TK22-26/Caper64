#include "inventory.hpp"

namespace recovered {
using namespace player;
namespace inv = inventory;
namespace {
constexpr Address previewList = revision(0x800BAFD8,0x800BB038);
constexpr Address projectionScale = revision(0x800BFDB8,0x800BFE18);
constexpr Address detailPanel = revision(0x800BB460,0x800BB4C0);
constexpr Address cursorPanel = revision(0x800B33EC,0x800B344C);
constexpr Address inventoryPanel = revision(0x800C026C,0x800C02CC);

// Bring very small or very large previews into a common apparent size. The
// bounds are applied before converting to one-eighth scale.
void normalizePreview(const Frame& frame,Address actorPtr) {
    const auto mem = frame.mem;
    const Address size = actorPtr+actor::size;
    const Word radius = mem.u32(size);
    if(radius>=36 && radius<=110) {
        for(unsigned i=0; i<12; i+=4)
            mem.put32(actorPtr+actor::scale+i,512);
        frame.cpu.r2 = 512;
        frame.cpu.r3 = 0x20000;
        return;
    }

    const Word target = (radius<36 ? 36u : 110u)*4096;
    if(!radius) { do_break(0x80047A10); return; }
    const Word x = (target/radius)>>3;
    const Word ySize = mem.u32(size);
    if(!ySize) { do_break(0x80047A2C); return; }
    const Word y = (target/ySize)>>3;
    const Word zSize = mem.u32(size);
    if(!zSize) { do_break(0x80047A48); return; }
    const Word z = (target/zSize)>>3;
    mem.put32(actorPtr+actor::scale,x);
    mem.put32(actorPtr+actor::scale+4,y);
    mem.put32(actorPtr+actor::scale+8,z);
    frame.cpu.r2 = extend(zSize);
    frame.cpu.r3 = extend(z);
}
} // namespace

void spin_selected_item(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x18,{Frame::s0,Frame::ra});
    const auto mem = frame.mem;
    const Address preview = Word(ctx->r4);
    ctx->r16 = extend(preview);
    ctx->r2 = extend(mem.u32(preview+actor::suspended));
    if(ctx->r2) return;

    const Word yaw = mem.u32(preview+actor::heading)-32;
    const Word showing = mem.u32(preview+actor::state);
    const Word selected = mem.u32(inv::selected);
    mem.put32(preview+actor::transformValid,0);
    mem.put32(preview+actor::heading,yaw);
    ctx->r2 = extend(yaw);
    ctx->r3 = extend(showing);
    if(showing==selected) return;

    mem.put32(preview+actor::state,selected);
    frame.call(revision(0x8005ACC8,0x8005AD18),{preview,selected});
    const Word index = mem.u32(inv::selected);
    ctx->r2 = extend(-1u);
    if(index==-1u) return;
    const Address name = mem.u32(inv::names)+index*16;
    const Address model = frame.call(entry::findModel,{mem.u32(world::archive),name});
    if(!model) return;
    if(!frame.call(entry::attachModel,{mem.u32(world::archive),preview,model,preview+0xA8,0})) return;

    const int height = int32_t(-60u*mem.u32(preview+actor::position+8));
    const int divisor = mem.s32(projectionScale);
    if(!divisor) { do_break(0x8004799C); return; }
    if(height==INT32_MIN && divisor==-1) { do_break(0x800479B4); return; }
    mem.put32(preview+actor::transformValid,0);
    for(unsigned i=0; i<12; i+=4) mem.put32(preview+actor::scale+i,4096);
    mem.put32(preview+actor::position+4,Word(height/divisor));
    frame.call(entry::enableActor,{preview});
    normalizePreview(frame,preview);
}

void create_item_preview(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x20,{Frame::ra});
    const Address preview = frame.call(entry::newActor,{previewList,13,0x800478E0,0,0,0,0x194});
    ctx->r3 = extend(-1u);
    if(!preview) return;
    frame.mem.put32(preview+actor::state,-1u);
    frame.mem.put32(preview+actor::position+8,-70u);
    frame.mem.put32(preview+actor::angles,512);
    frame.mem.put32(preview+actor::heading,0);
    frame.mem.put32(preview+actor::angles+8,19);
    ctx->r3 = 19;
}

void release_inventory_art(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    inv::freePointer(frame,inventoryPanel);
    inv::freePointer(frame,detailPanel);
    inv::freePointer(frame,cursorPanel);
}

void load_inventory_art(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    constexpr Address panel = revision(0x00A49950,0x00A499B0);
    constexpr Address detail = revision(0x00A50A20,0x00A50A80);
    constexpr Address cursor = revision(0x00A51DD0,0x00A51E30);
    constexpr Address end = revision(0x00A529F0,0x00A52A50);
    struct Segment { Address output, first, last; };
    constexpr Segment segments[] = {
        {detailPanel,detail,cursor}, {cursorPanel,cursor,end}, {inventoryPanel,panel,detail}
    };
    for(const auto& segment : segments) {
        const Address data = frame.call(revision(0x80068C70,0x80068CC0),
                                        {segment.first,segment.last-segment.first});
        frame.mem.put32(segment.output,data);
        if(!data) return;
        frame.call(0x800426CC,{data});
    }
    ctx->r2 = 1;
}

void create_inventory_model(uint8_t* ram,recomp_context* ctx) {
    const Address name = Word(ctx->r4);
    Frame frame(ram,ctx,__func__,0x30,0x20,{Frame::s0,Frame::ra,Frame::s1});
    const auto mem = frame.mem;
    auto find = [&](Address key) {
        return frame.call(entry::findModel,{mem.u32(world::archive),key});
    };
    Address model = find(name);
    if(!model) model = find(inv::baseName);
    if(!model) return;
    ctx->r17 = extend(model);

    const Word bytes = (mem.u32(model)+1)*4;
    const Address item = frame.call(entry::newActor,{inv::itemModels,1,0,0,0,0,bytes});
    ctx->r16 = extend(item);
    if(!item) return;
    const Address base = find(inv::baseName);
    // The base attachment failure also returns the actor. Only a failed
    // second attachment releases it; this asymmetry is in both revisions.
    if(frame.call(entry::attachModel,{mem.u32(world::archive),item,base,item+0xA4,0})) {
        if(!frame.call(entry::attachModel,{mem.u32(world::archive),item,model,item+0xA8,mem.u32(item+0xA4)})) {
            frame.call(entry::releaseActor,{item});
            ctx->r2 = 0;
            return;
        }
        frame.call(entry::enableActor,{item});
    }
    ctx->r2 = extend(item);
}

void release_inventory_models(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    frame.call(revision(0x8005B2D0,0x8005B320),{inv::itemModels});
    ctx->r2 = extend(frame.mem.u32(inv::menuCount));
    if(ctx->r2) frame.call(inv::release,{frame.mem.u32(inv::menuData)});
}
} // namespace recovered
