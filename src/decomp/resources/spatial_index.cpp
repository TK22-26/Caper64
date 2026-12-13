#include "scene.hpp"
#include <algorithm>

namespace recovered {
using namespace scene;

namespace {
// A spatial index owns two contiguous arrays. Columns, keyed by X >> 15,
// reference half-open ranges of entries ordered by Z. Entries retain both
// a snapshot of Z and a pointer to the object at the time of sorting.
constexpr uint32_t index_header=12, column_bytes=16, entry_bytes=8;
constexpr uint32_t x=12, y=16, z=20, radius=0x3c, result_link=0x88;
constexpr Address sort_entries = revision(0x8007F710,0x8007F770);
constexpr Address compare_positions = revision(0x8005CF54,0x8005CFA4);

uint32_t column_number(uint32_t value) { return uint32_t(int32_t(value)>>15); }

uint32_t entry_column(Memory m, Address entry) {
    return column_number(m.u32(m.u32(entry+4)+x));
}

uint32_t measure_columns(Frame& f, Address entries, uint32_t count) {
    if (!count) return 0;
    auto last = entry_column(f.mem,entries);
    uint32_t columns = 1;
    for (unsigned i=1; i<count; ++i) {
        const auto column = entry_column(f.mem,entries+i*entry_bytes);
        if (column!=last) ++columns;
        last = column;
    }
    if (count>1) f.cpu.r3 = extend(entries+count*entry_bytes);
    f.cpu.r6 = extend(last);
    f.cpu.r7 = extend(count);
    return columns;
}

void fill_columns(Frame& f, Address index, Address entries, uint32_t count) {
    if (!count) return;
    const auto m = f.mem;
    Address column = index+index_header;
    uint32_t key = entry_column(m,entries);
    m.put32(column+4,entries);
    m.put32(column+8,entries+entry_bytes);
    m.put32(column,key);
    for (unsigned i=1; i<count; ++i) {
        const Address entry = entries+i*entry_bytes;
        const uint32_t current = entry_column(m,entry);
        if (current!=key) {
            column += column_bytes;
            m.put32(column,current);
            m.put32(column+4,entry);
            key = current;
        }
        m.put32(column+8,entry+entry_bytes);
    }
    f.cpu.r3 = extend(count==1 ? entries+entry_bytes : column-index_header);
}

Address lower_bound_key(Memory m, Address first, Address last, uint32_t stride, uint32_t key) {
    while (first!=last) {
        const Address middle = first + ((last-first)/(2*stride))*stride;
        if (int32_t(m.u32(middle)-key)<0) first = middle+stride;
        else last = middle;
    }
    return first;
}

uint32_t magnitude(uint32_t delta) {
    return int32_t(delta)<0 ? 0u-delta : delta;
}

bool within_sphere(uint32_t dx, uint32_t dy, uint32_t dz, uint32_t reach) {
    // The game skips the square test once the radius needs more than
    // 16 bits. Narrower sums deliberately wrap in the low product word.
    return reach>=65536 || dx*dx+dy*dy+dz*dz < reach*reach;
}

struct Sphere {
    uint32_t cx, cy, cz, radius;
    bool includes(Memory m, Address item, uint32_t depth) const {
        const uint32_t dx = magnitude(cx-m.u32(item+x));
        const uint32_t dy = magnitude(cy-m.u32(item+y));
        const uint32_t dz = magnitude(cz-depth);
        const uint32_t reach = radius+m.u32(item+0x3c);
        return int32_t(dx-reach)<0 && int32_t(dy-reach)<0 && int32_t(dz-reach)<0 &&
               within_sphere(dx,dy,dz,reach);
    }
};

Address query_columns(Memory m, Address index, Address center, uint32_t range,
                      Address head, recomp_context& cpu) {
    const Address end = m.u32(index+4);
    Address column = index+index_header;
    cpu.r3 = extend(column);
    if (column==end) return head;
    const uint32_t cx = m.u32(center);
    const uint32_t margin = range+m.u32(index);
    column = lower_bound_key(m,column,end,column_bytes,column_number(cx-margin));
    cpu.r3 = extend(column);
    if (column==end) return head;

    const Sphere query{cx,m.u32(center+4),m.u32(center+8),range};
    const uint32_t x_max = column_number(cx+margin);
    const uint32_t z_min = query.cz-margin, z_max = query.cz+margin;
    for (; column!=end; column+=column_bytes) {
        if (int32_t(m.u32(column)-x_max)>0) break;
        const Address stop = m.u32(column+8);
        Address entry = lower_bound_key(m,m.u32(column+4),stop,entry_bytes,z_min);
        for (; entry!=stop; entry+=entry_bytes) {
            const uint32_t depth = m.u32(entry);
            if (int32_t(depth-z_max)>=0) break;
            const Address item = m.u32(entry+4);
            if (query.includes(m,item,depth)) {
                m.put32(item+result_link,head);
                head = item;
            }
        }
    }
    cpu.r3 = extend(column);
    return head;
}
} // namespace

void object_compare_positions(uint8_t* ram, recomp_context* ctx) {
    const Memory m{ram,__func__};
    const Address left = m.u32(uint32_t(ctx->r4)+4);
    const Address right = m.u32(uint32_t(ctx->r5)+4);
    int32_t a = m.s32(left+x)>>15;
    int32_t b = m.s32(right+x)>>15;
    if (a==b) {
        a = m.s32(left+z);
        b = m.s32(right+z);
    }
    ctx->r2 = extend(uint32_t((a>b)-(a<b)));
    ctx->r3 = extend(uint32_t(b));
}

void object_create_index(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,40,16,5};
    const auto m = f.mem;
    const Address head = uint32_t(ctx->r4);
    uint32_t count = 0, largest = 0;
    for (Address item=head; item; item=m.u32(item+Object::next)) {
        largest = std::max(largest,m.u32(item+radius));
        ++count;
    }
    const Address entries = f.call(entry::allocate,count*entry_bytes);
    ctx->r3 = extend(head);
    if (!entries) return;

    count = 0;
    for (Address item=head; item; item=m.u32(item+Object::next)) {
        const Address slot = entries+entry_bytes*count++;
        const uint32_t depth = m.u32(item+z);
        m.put32(slot+4,item);
        m.put32(slot,depth);
    }
    ctx->r3 = 0;
    f.call(sort_entries,entries,count,entry_bytes,compare_positions);
    const auto columns = measure_columns(f,entries,count);
    const uint32_t bytes = index_header+columns*column_bytes;
    const Address index = f.call(entry::allocate,bytes);
    if (!index) {
        f.call(entry::release,entries);
        ctx->r2 = 0;
        return;
    }
    m.put32(index+4,index+bytes);
    m.put32(index+8,entries);
    m.put32(index,largest);
    fill_columns(f,index,entries,count);
    ctx->r2 = extend(index);
}

void object_release_index(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const Address index = uint32_t(ctx->r4);
    f.call(entry::release,f.mem.u32(index+8));
    f.call(entry::release,index);
}

static void query_linked_list(Memory m, recomp_context* ctx, unsigned next_link) {
    Address item = uint32_t(ctx->r4), head = uint32_t(ctx->r7);
    ctx->r2 = extend(head);
    if (!item) return;
    const bool first_only = m.u32(uint32_t(ctx->r29)+16)!=0;
    const Address center = uint32_t(ctx->r5);
    const Sphere query{m.u32(center),m.u32(center+4),m.u32(center+8),uint32_t(ctx->r6)};
    while (item) {
        // The linear scan can reject an object after reading X alone.
        const uint32_t dx = magnitude(query.cx-m.u32(item+x));
        const uint32_t reach = query.radius+m.u32(item+radius);
        const Address next = m.u32(item+next_link);
        if (int32_t(reach-dx)>0) {
            const uint32_t dz = magnitude(query.cz-m.u32(item+z));
            if (int32_t(reach-dz)>0) {
                const uint32_t dy = magnitude(query.cy-m.u32(item+y));
                if (int32_t(reach-dy)>0 && within_sphere(dx,dy,dz,reach)) {
                    m.put32(item+result_link,head);
                    head = item;
                    if (first_only) break;
                }
            }
        }
        item = next;
    }
    ctx->r2 = extend(head);
}

void object_query_list(uint8_t* ram, recomp_context* ctx) {
    query_linked_list({ram,__func__},ctx,Object::next);
}

void object_query_secondary_list(uint8_t* ram, recomp_context* ctx) {
    query_linked_list({ram,__func__},ctx,0x68);
}

void object_query_index(uint8_t* ram, recomp_context* ctx) {
    // The optimized leaf saves s0..s6 in a 28-byte frame with no RA slot.
    Frame f{ram,ctx,__func__,28,0,7,false};
    const Address head = query_columns(f.mem,uint32_t(ctx->r4),uint32_t(ctx->r5),
                                       uint32_t(ctx->r6),uint32_t(ctx->r7),*ctx);
    ctx->r2 = extend(head);
}
} // namespace recovered
