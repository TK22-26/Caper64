#include "scene.hpp"

namespace recovered {
using namespace scene;

namespace {
constexpr Address buckets = revision(0x800B3158,0x800B31B8);
constexpr Address camera_slot = revision(0x800C0D88,0x800C0DE8);
constexpr Address eye = revision(0x800BB948,0x800BB9A8);
constexpr Address camera_basis = revision(0x800C0900,0x800C0960);
constexpr Address index_slot = revision(0x800B2F90,0x800B2FF0);
constexpr Address dynamic_list = revision(0x800BBAB8,0x800BBB18);
constexpr Address list_a = revision(0x800BB03C,0x800BB09C);
constexpr Address list_b = revision(0x800BAFD8,0x800BB038);
constexpr Address transform = revision(0x800577F0,0x80057840);
constexpr Address query_index = revision(0x800694B0,0x80069500);
constexpr Address query_list = revision(0x800692B0,0x80069300);
constexpr Address sort_visible = revision(0x8005CAC8,0x8005CB18);
constexpr uint32_t bucket_count = 48, temporary_link = 0x88;

uint32_t coordinate(Memory m, unsigned i) { return uint32_t(m.s32(eye+4*i)/4096); }

uint32_t projected_limit(uint32_t depth, uint32_t factor, uint32_t radius) {
    return uint32_t(int32_t(depth*factor)>>12)+radius;
}

void classify(Frame& f, Address item) {
    const auto m = f.mem;
    const Address relative = f.sp+16, view = f.sp+32;
    for (unsigned i=0; i<3; ++i) {
        const auto origin = coordinate(m,i);
        const auto position = m.u32(item+12+4*i);
        m.put32(relative+4*i,position-origin);
        if (i==2) f.cpu.r3 = extend(origin);
    }
    f.call(transform,eye-0x30,relative,view);

    // Depth increases away from the camera. Expand the bounds by the
    // object's radius so a partially visible model remains in the list.
    const uint32_t distance = 0u-m.u32(view+8);
    m.put32(view+8,distance);
    const uint32_t radius = m.u32(item+0x3c);
    const Address camera = m.u32(camera_slot);
    const uint32_t depth = distance+radius;
    m.put32(view+8,depth);
    f.cpu.r3 = extend(radius);
    f.cpu.r7 = extend(depth);
    if (int32_t(depth)<=m.s32(camera+0x5c)) return;
    const auto horizontal = scooby_scene_limit(camera,m.u32(camera+0x6c));
    const auto vertical = m.u32(camera+0x70);
    const auto extent = m.u32(item+0x3c);
    const uint32_t width = projected_limit(depth,horizontal,extent);
    const uint32_t height = projected_limit(depth,vertical,extent);
    f.cpu.r3 = extend(height);
    const auto x = m.s32(view);
    if (x>int32_t(width) || x<int32_t(0u-width)) return;
    const auto y = m.s32(view+4);
    if (y>int32_t(height) || y<int32_t(0u-height)) return;

    const uint32_t bucket = uint32_t(int32_t(depth)>>10);
    m.put32(view+8,bucket);
    if (int32_t(bucket)>=int32_t(bucket_count)) m.put32(view+8,bucket_count-1);
    const auto prior = m.u32(buckets+4*m.u32(view+8));
    m.put32(item+temporary_link,prior);
    m.put32(buckets+4*m.u32(view+8),item);
}

void collect_owned(Frame& f, Address list) {
    const Address head = f.mem.u32(list);
    for (Address item=head; item; item=f.mem.u32(item+Object::next))
        f.mem.put32(item+temporary_link,f.mem.u32(item+Object::next));
    f.cpu.r3 = 0;
    f.call(sort_visible,head);
}
} // namespace

void object_reset_depth_buckets(uint8_t* ram, CpuContext* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    f.call(entry::fill,buckets,4*bucket_count,0);
}

void object_sort_visible(uint8_t* ram, CpuContext* ctx) {
    Frame f{ram,ctx,__func__,72,48,5};
    uint32_t visited = 0;
    Address item = uint32_t(ctx->r4);
    while (item) {
        const bool hidden = f.mem.u32(item+0x40)!=0;
        // Insertion reuses this very link. Cache the successor first.
        const Address next = f.mem.u32(item+temporary_link);
        if (!hidden) classify(f,item);
        item = next;
        ++visited;
    }
    ctx->r2 = extend(visited);
}

void object_collect_near_camera(uint8_t* ram, CpuContext* ctx) {
    Frame f{ram,ctx,__func__,80,72,1};
    const auto m = f.mem;
    const Address forward = f.sp+24, rotated = f.sp+40, center = f.sp+56;
    const Address camera = m.u32(camera_slot);
    m.put32(forward,0);
    m.put32(forward+4,0);
    const int32_t depth = int32_t(0u-m.u32(camera+0x60));
    m.put32(forward+8,uint32_t(depth/2));
    ctx->r3 = depth<0;
    f.call(transform,camera_basis,forward,rotated);
    for (unsigned i=0; i<3; ++i) {
        const auto origin = coordinate(m,i);
        m.put32(center+4*i,m.u32(rotated+4*i)+origin);
        if (i==2) ctx->r3 = extend(origin);
    }
    const Address index = m.u32(index_slot);
    const int32_t reach = m.s32(m.u32(camera_slot)+0x60)/2;
    const Address static_hits = f.call(query_index,index,center,reach,0);
    const Address active_camera = m.u32(camera_slot);
    const Address moving = m.u32(dynamic_list);
    const int32_t current_reach = m.s32(active_camera+0x60)/2;
    ctx->r3 = extend(active_camera);
    m.put32(f.sp+16,0); // include all matches in the moving-object list
    const Address all_hits = f.call(query_list,moving,center,current_reach,static_hits);
    f.call(sort_visible,all_hits);
}

void object_sort_list_a(uint8_t* ram, CpuContext* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    collect_owned(f,list_a);
}

void object_sort_list_b(uint8_t* ram, CpuContext* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    collect_owned(f,list_b);
}

void object_average_position(uint8_t* ram, CpuContext* ctx) {
    const Memory m{ram,__func__};
    const Address output = uint32_t(ctx->r5);
    m.put32(output+8,0);
    m.put32(output+4,0);
    m.put32(output,0);
    int32_t count = 0;
    for (Address item=uint32_t(ctx->r4); item; item=m.u32(item+temporary_link)) {
        for (unsigned i=0; i<12; i+=4) {
            const auto sum = m.u32(output+i);
            m.put32(output+i,sum+m.u32(item+12+i));
        }
        ++count;
    }
    ctx->r5 = count;
    ctx->r6 = extend(output);
    if (!count) return;
    const int32_t x = m.s32(output)/count;
    const int32_t y = m.s32(output+4)/count;
    const int32_t z = m.s32(output+8)/count;
    m.put32(output,uint32_t(x));
    m.put32(output+4,uint32_t(y));
    m.put32(output+8,uint32_t(z));
    ctx->r4 = extend(uint32_t(x));
    ctx->r3 = extend(uint32_t(y));
    ctx->r2 = extend(uint32_t(z));
}
} // namespace recovered
