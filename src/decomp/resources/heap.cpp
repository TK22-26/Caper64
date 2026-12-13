#include "resource_calls.hpp"

namespace recovered {
namespace {
using namespace resources;

// The physically ordered heap coexists with a singly linked list of only
// the free blocks. The first word is the full extent, including the 16-byte
// header. Word 1 is either the free successor or the allocator's return PC.
struct Heap {
    Memory mem;
    static constexpr Address count = revision(0x800BB810,0x800BB870);
    static constexpr Address first_free = revision(0x800C0DAC,0x800C0E0C);
    static constexpr Address start = revision(0x800C0654,0x800C06B4);
    static constexpr Address length = revision(0x800BAF24,0x800BAF84);
    static constexpr uint32_t header = 16;

    uint32_t extent(Address block) const { return mem.u32(block); }
    Address next(Address block) const { return mem.u32(block+4); }
    void link(Address previous, Address successor) {
        mem.put32(previous ? previous+4 : first_free,successor);
    }

    struct Candidate {
        Address previous, block, successor;
        uint32_t remainder;
    };
    Address take(uint32_t requested, bool high, uint32_t return_pc, recomp_context& cpu) {
        const uint32_t space = (requested + header + 15u) & ~15u;
        Candidate fit{};
        Address previous = 0;
        for (Address block=mem.u32(first_free); block;) {
            const uint32_t size = extent(block);
            const Address successor = next(block);
            cpu.r3 = extend(size);  // final inspected extent survives in v1
            const uint32_t remainder = size-space;
            if (int32_t(remainder) >= 0) {
                fit = {previous,block,successor,remainder};
                if (!high) break;
            }
            previous = block;
            block = successor;
        }
        if (!fit.block) return 0;

        // The low allocator takes the first suitable block from its start.
        // The high allocator takes the last fit, from the end of that block.
        const Address block = fit.block + (high ? fit.remainder : 0);
        const Address residual = fit.block + (high ? 0 : space);
        const uint32_t allocations = mem.u32(count)+1;
        if (high && fit.remainder) mem.put32(count,allocations);
        mem.put32(block,space);
        if (!high || !fit.remainder) mem.put32(count,allocations);
        mem.put32(block+4,return_pc);
        if (fit.remainder) {
            link(fit.previous,residual);
            mem.put32(residual,fit.remainder);
            mem.put32(residual+4,fit.successor);
        } else {
            link(fit.previous,fit.successor);
        }
        return block+header;
    }

    void release(Address ptr, recomp_context& cpu) {
        mem.put32(count,mem.u32(count)-1);
        Address block = ptr-header;
        Address previous = 0;
        Address successor = mem.u32(first_free);
        uint32_t size = extent(block);
        while (successor && int32_t(successor-block)<=0) {
            previous = successor;
            successor = next(successor);
        }
        mem.put32(block+4,successor);
        const auto previous_size = previous ? extent(previous) : 0;
        link(previous,block);

        // Coalesce with each touching neighbor. The obsolete header is left
        // in place: the original code doesn't clear newly freed payloads.
        if (previous && previous+previous_size==block) {
            size += previous_size;
            block = previous;
            mem.put32(block,size);
            mem.put32(block+4,successor);
        }
        const auto end = block+size;
        const auto following = successor ? next(successor) : end;
        if (successor && end==successor) {
            size += extent(successor);
            mem.put32(block+4,following);
            mem.put32(block,size);
        }
        cpu.r2 = extend(successor);
        cpu.r3 = extend(following);
    }
};
}

void heap_initialize(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    const uint32_t base = uint32_t(ctx->r4);
    const uint32_t length = uint32_t(ctx->r5) & ~7u;
    mem.put32(Heap::count,0);
    mem.put32(Heap::first_free,base);
    mem.put32(Heap::start,base);
    mem.put32(Heap::length,length);
    mem.put32(base,length);
    mem.put32(base+4,0);
    ctx->r5 = extend(length);
}

void heap_allocation_count(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    ctx->r2 = extend(mem.u32(Heap::count));
}

// Returns the address of the first malformed header, or zero when the
// physical block walk ends exactly at the arena boundary.
void heap_check_blocks(uint8_t* ram, recomp_context* ctx) {
    Heap heap{{ram,__func__}};
    auto block = heap.mem.u32(Heap::start);
    const auto end = block + heap.mem.u32(Heap::length);
    while (block != end) {
        const auto size = heap.extent(block);
        ctx->r3 = extend(size);
        if (((size | heap.next(block)) & 3) || int32_t(end-(block+size))<0) {
            ctx->r2 = extend(block);
            return;
        }
        block += size;
    }
    ctx->r2 = 0;
}

void heap_free_bytes(uint8_t* ram, recomp_context* ctx) {
    Heap heap{{ram,__func__}};
    uint32_t available = 0;
    for (auto block = heap.mem.u32(Heap::first_free); block; block=heap.next(block)) {
        const auto size = heap.extent(block);
        available += size-Heap::header;
        ctx->r3 = extend(size);
    }
    ctx->r2 = extend(available);
}

void heap_take_low(uint8_t* ram, recomp_context* ctx) {
    Heap heap{{ram,__func__}};
    ctx->r2 = extend(heap.take(uint32_t(ctx->r4),false,uint32_t(ctx->r31),*ctx));
}
void heap_take_high(uint8_t* ram, recomp_context* ctx) {
    Heap heap{{ram,__func__}};
    ctx->r2 = extend(heap.take(uint32_t(ctx->r4),true,uint32_t(ctx->r31),*ctx));
}
void heap_return_block(uint8_t* ram, recomp_context* ctx) {
    Heap heap{{ram,__func__}};
    heap.release(uint32_t(ctx->r4),*ctx);
}

// Argument order is destination, byte count, byte value (unlike memset).
void heap_fill(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    uint32_t out = uint32_t(ctx->r4);
    uint32_t bytes = uint32_t(ctx->r5);
    const uint32_t value = uint32_t(ctx->r6);
    while (bytes && (out & 3)) {
        mem.put8(out++,uint8_t(value));
        --bytes;
    }
    ctx->r3 = extend(value << 8);
    ctx->r2 = out & 3;
    if (!(out&3)) ctx->r7=bytes>=4 ? extend(~0u) : 0;
    if (bytes >= 4) {
        const auto pair = (value << 8) | value;
        const auto pattern = (pair << 16) | pair;
        ctx->r2 = ctx->r3 | ctx->r6;
        ctx->r6=extend(pattern);
        while (bytes >= 4) {
            mem.put32(out,pattern);
            out += 4;
            bytes -= 4;
        }
    }
    while (bytes--) mem.put8(out++,uint8_t(value));
    ctx->r4=extend(out);
    ctx->r5=extend(~0u);
}

namespace {
using namespace resources;
// The wrappers restore the prior interrupt mask even when allocation fails.
void serialized_heap_operation(Frame& frame, Address operation) {
    auto& cpu = frame.cpu;
    const auto argument = uint32_t(cpu.r4);
    const uint32_t previous = frame.call(entry::set_mask,1u);
    const auto result = operation == entry::available ? frame.call(operation)
                                                     : frame.call(operation,argument);
    frame.call(entry::set_mask,previous);
    if (operation != entry::give_back) cpu.r2 = extend(result);
}
}

void resource_free_capacity(uint8_t* ram, recomp_context* ctx) {
    Frame frame{ram,ctx,__func__,24,16,1};
    serialized_heap_operation(frame,entry::available);
}
void resource_allocate(uint8_t* ram, recomp_context* ctx) {
    Frame frame{ram,ctx,__func__,24,16,1};
    serialized_heap_operation(frame,entry::take_low);
}
void resource_allocate_high(uint8_t* ram, recomp_context* ctx) {
    Frame frame{ram,ctx,__func__,24,16,1};
    serialized_heap_operation(frame,entry::take_high);
}
void resource_deallocate(uint8_t* ram, recomp_context* ctx) {
    Frame frame{ram,ctx,__func__,24,16,1};
    serialized_heap_operation(frame,entry::give_back);
}
void resource_allocate_clear(uint8_t* ram, recomp_context* ctx) {
    Frame frame{ram,ctx,__func__,32,16,3};
    const auto size = uint32_t(ctx->r4);
    auto previous = frame.call(entry::set_mask,1u);
    const auto block = frame.call(entry::take_low,size);
    if (block) frame.call(entry::fill,block,size,0u);
    frame.call(entry::set_mask,previous);
    ctx->r2 = extend(block);
}
void resource_arena_initialize(uint8_t* ram, recomp_context* ctx) {
    Frame frame{ram,ctx,__func__,32,16,2};
    const auto arena = uint32_t(ctx->r4);
    const auto size = uint32_t(ctx->r5);
    constexpr auto create_queue = revision(0x80076560,0x800765B0);
    frame.call(create_queue,revision(0x80095650,0x800956B0),revision(0x80095668,0x800956C8),1u);
    frame.call(entry::fill,arena,size,0u);
    const uint32_t base = (arena+15) & ~15u;
    frame.call(entry::init_heap,base,size-(base-arena));
    ctx->r2 = 1;
}
} // namespace recovered
