#include "geometry.h"

namespace recovered {
using namespace geometry;
namespace {

constexpr uint32_t groups = revision(0x800BBA10,0x800BBA70);
constexpr uint32_t random_state = revision(0x80090050,0x800900B0);
constexpr auto watch = revision(0x8005ADC0,0x8005AE10);
constexpr auto unwatch = revision(0x8005ADEC,0x8005AE3C);
constexpr auto overlapping = revision(0x800693B0,0x80069400);
constexpr auto contacts = revision(0x800694B0,0x80069500);

uint32_t head(Memory mem, unsigned group) {
    return mem.u32(groups + 4 * group);
}

void combine(Memory mem, recomp_context& cpu, uint32_t flags, uint32_t result) {
    cpu.r3 = extend(mem.u32(flags) | result);
    mem.put32(flags, cpu.r3);
}

// Callers can supply a handler or let the contacted object handle the
// interaction. The two conventions pass the active object on opposite sides.
void interact(Memory mem, recomp_context& cpu, uint32_t active, uint32_t other,
              uint32_t handler, uint32_t flags) {
    if (handler) {
        cpu.r4 = extend(active);
        cpu.r5 = extend(other);
    } else {
        handler = mem.u32(other + 144);
        cpu.r4 = extend(other);
        if (!handler) return;
        cpu.r5 = extend(active);
    }
    invoke(handler, mem.ram, &cpu);
    combine(mem, cpu, flags, cpu.r2);
}

} // namespace

void set_random_seed(uint8_t* ram, recomp_context* ctx) {
    Memory{ram, __func__}.put32(random_state, ctx->r4);
}

void random_below(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    // Linear congruential generator with a 16-bit state.
    const uint32_t next = (mem.u32(random_state) * 31821u + 0x3619) & 0xffff;
    mem.put32(random_state, next);
    uint32_t scaled = next * uint32_t(ctx->r4);
    if (int32_t(scaled) < 0) scaled += 0xffff;
    ctx->r3 = extend(scaled);
    ctx->r2 = extend(int32_t(scaled) >> 16);
}

void find_object_by_id(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    uint32_t item = head(mem, ctx->r4);
    ctx->r2 = 0;
    while (item) {
        const bool found = mem.u32(item + 8) == uint32_t(ctx->r5);
        const auto next = mem.u32(item + 104);
        ctx->r3 = next != 0;
        if (found) {
            ctx->r2 = extend(item);
            return;
        }
        item = next;
    }
}

void object_count(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    unsigned count = 0;
    for (auto item = head(mem, ctx->r4); item; item = mem.u32(item + 104)) ++count;
    ctx->r2 = extend(count);
    ctx->r3 = 0;
}

void intersect_ground_plane(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 3};
    const uint32_t a = ctx->r4, b = ctx->r5, out = ctx->r6;
    const auto height = mem.s32(a + 4);
    if (!height) {
        const auto point = integer_vector(mem, a);
        store(mem, out, point);
        ctx->r3 = extend(point.y);
    } else {
        const auto other = mem.s32(b + 4);
        if ((height > 0 && other > 0) || (height < 0 && other < 0)) {
            ctx->r2 = 0;
            return;
        }
        mem.put32(out + 4, 0);
        for (unsigned axis : {0u,8u}) {
            ctx->r4 = extend(mem.u32(a + axis) - mem.u32(b + axis));
            const auto y = mem.u32(a + 4);
            ctx->r5 = extend(y);
            ctx->r6 = extend(y - mem.u32(b + 4));
            invoke(revision(0x80057730,0x80057780), ram, ctx);
            ctx->r3 = extend(mem.u32(a + axis) - uint32_t(ctx->r2));
            mem.put32(out + axis, ctx->r3);
        }
    }
    ctx->r2 = 1;
}

void watch_next_object(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 0};
    ctx->r4 = extend(mem.u32(ctx->r4 + 104));
    invoke(watch, ram, ctx);
}

void visit_overlapping_objects(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 80, 56, 5};
    const uint32_t active = ctx->r4, handler = ctx->r6, flags = ctx->r7;
    const auto active_ref = frame.base + 24, next_ref = frame.base + 40;
    mem.put32(flags, 0);
    auto search = [&](uint32_t start) {
        mem.put32(frame.base + 16, 1);
        ctx->r4 = extend(start);
        ctx->r5 = extend(active + 12);
        ctx->r6 = extend(mem.u32(active + 60));
        ctx->r7 = 0;
        invoke(overlapping, ram, ctx);
        return uint32_t(ctx->r2);
    };

    uint32_t candidate = search(ctx->r5);
    if (!candidate) {
        ctx->r2 = extend(active);
        return;
    }
    // Callbacks can remove either object. Keep the active and successor
    // references registered while dispatching each interaction.
    ctx->r4 = extend(active);
    ctx->r5 = extend(active_ref);
    mem.put32(active_ref + 4, 0);
    invoke(watch, ram, ctx);
    mem.put32(next_ref + 4, revision(0x80068E94,0x80068EE4));
    while (candidate && mem.u32(active_ref)) {
        ctx->r4 = extend(mem.u32(candidate + 104));
        ctx->r5 = extend(next_ref);
        invoke(watch, ram, ctx);
        interact(mem, *ctx, active, candidate, handler, flags);
        candidate = mem.u32(next_ref);
        ctx->r4 = extend(next_ref);
        invoke(unwatch, ram, ctx);
        if (!candidate) break;
        if (mem.u32(active_ref)) candidate = search(candidate);
    }
    const auto result = mem.u32(active_ref);
    ctx->r4 = extend(active_ref);
    invoke(unwatch, ram, ctx);
    ctx->r2 = extend(result);
}

void visit_contacts(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 56, 32, 4};
    const uint32_t active = ctx->r4, handler = ctx->r6, flags = ctx->r7;
    const auto active_ref = frame.base + 16;
    mem.put32(flags, 0);
    ctx->r4 = ctx->r5;
    ctx->r5 = extend(active + 12);
    ctx->r6 = extend(mem.u32(active + 60));
    ctx->r7 = 0;
    invoke(contacts, ram, ctx);
    auto contact = uint32_t(ctx->r2);
    if (!contact) {
        ctx->r2 = extend(active);
        return;
    }
    mem.put32(active_ref + 4, 0);
    ctx->r4 = extend(active);
    ctx->r5 = extend(active_ref);
    invoke(watch, ram, ctx);
    while (contact && mem.u32(active_ref)) {
        interact(mem, *ctx, active, contact, handler, flags);
        contact = mem.u32(contact + 136);
    }
    const auto result = mem.u32(active_ref);
    ctx->r4 = extend(active_ref);
    invoke(unwatch, ram, ctx);
    ctx->r2 = extend(result);
}

void visit_contact_groups(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 48, 32, 2};
    const auto handler = ctx->r5;
    const uint32_t flags = ctx->r6, temporary = frame.base + 24;
    mem.put32(flags, 0);
    ctx->r5 = extend(mem.u32(revision(0x800B2F90,0x800B2FF0)));
    ctx->r6 = handler;
    ctx->r7 = extend(temporary);
    invoke(revision(0x80068FE0,0x80069030), ram, ctx);
    combine(mem, *ctx, flags, mem.u32(temporary));
    if (!ctx->r2) return;
    constexpr auto list = revision(0x8008494C,0x800849AC);
    ctx->r4 = ctx->r2;
    ctx->r5 = extend(list);
    ctx->r6 = extend(mem.u32(list + 8));
    ctx->r7 = handler;
    mem.put32(frame.base + 16, temporary);
    invoke(revision(0x80069140,0x80069190), ram, ctx);
    combine(mem, *ctx, flags, mem.u32(temporary));
}

void visit_object_groups(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 56, 24, 6};
    auto active = ctx->r4;
    const uint32_t list = ctx->r5, count = ctx->r6;
    const auto handler = ctx->r7;
    const auto flags = mem.u32(frame.base + 72);
    mem.put32(flags, 0);
    ctx->r3 = count != 0;
    for (unsigned i = 0; active && i < count; ++i) {
        ctx->r4 = active;
        ctx->r5 = extend(head(mem, mem.u32(list + i*4)));
        ctx->r6 = handler;
        ctx->r7 = extend(frame.base + 16);
        invoke(revision(0x80068EB0,0x80068F00), ram, ctx);
        active = ctx->r2;
        combine(mem, *ctx, flags, mem.u32(frame.base + 16));
        ctx->r3 = i + 1 < count;
    }
    ctx->r2 = active;
}

void collect_group_overlaps(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 64, 32, 6};
    const uint32_t list = ctx->r4, count = ctx->r5;
    const auto position = ctx->r6, radius = ctx->r7;
    ctx->r7 = extend(mem.u32(frame.base + 80));
    for (uint32_t i = 0; i < count; ++i) {
        const auto group = mem.u32(list + 4*i);
        mem.put32(frame.base + 16, 0);
        ctx->r4 = extend(head(mem, group));
        ctx->r5 = position;
        ctx->r6 = radius;
        invoke(overlapping, ram, ctx);
        ctx->r7 = ctx->r2;
    }
    ctx->r2 = ctx->r7;
}

} // namespace recovered
