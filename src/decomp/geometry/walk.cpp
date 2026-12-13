#include "geometry.h"

namespace recovered {
using namespace geometry;
namespace {

bool heading_out(Memory mem, recomp_context& cpu, Triangle face, unsigned edge, uint32_t delta) {
    const float nx = mem.f32(face.normal(edge)), nz = mem.f32(face.normal(edge) + 4);
    const float dot = mem.f32(delta) * nx + mem.f32(delta + 8) * nz;
    cpu.f0.fl = 0.0f;
    return dot < 0;
}

// The game passes the first segment in registers and the other one on
// the stack. Intersection coordinates occupy two independent float slots.
bool cross_edge(Memory mem, recomp_context& cpu, Triangle face, unsigned edge,
                float x, uint32_t from, uint32_t to, uint32_t hit_x, uint32_t hit_z) {
    const uint32_t stack = cpu.r29;
    mem.putf(stack + 16, x);
    mem.putf(stack + 20, mem.f32(from + 8));
    mem.putf(stack + 24, mem.f32(to));
    cpu.f0.fl = mem.f32(to + 8);
    mem.put32(stack + 32, hit_x);
    mem.put32(stack + 36, hit_z);
    mem.putf(stack + 28, cpu.f0.fl);
    cpu.f12.fl = mem.f32(face.vertex(edge));
    cpu.f14.fl = mem.f32(face.vertex(edge) + 8);
    cpu.r6 = extend(mem.u32(face.vertex(edge + 1)));
    cpu.r7 = extend(mem.u32(face.vertex(edge + 1) + 8));
    invoke(revision(0x80064074,0x800640C4), mem.ram, &cpu);
    return cpu.r2 != 0;
}

int32_t height_error(uint32_t height, uint32_t y) {
    const int32_t delta = height - y;
    return delta < 0 ? int32_t(y - height) : delta;
}

} // namespace

void find_floor_triangle(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 56, 24, 6};
    const uint32_t mesh = ctx->r4, point = ctx->r5;
    const auto base = mem.u32(mesh + 4);
    ctx->r3 = extend(mem.u32(mesh));
    mem.put32(triangle_list, base);
    uint32_t best = 0, height = 0;
    if (ctx->r3) {
        uint32_t index = 0;
        do {
            auto current = [&] { return mem.u32(triangle_list) + index * triangle_stride; };
            ctx->r4 = extend(current());
            ctx->r5 = extend(point);
            invoke(revision(0x8006489C,0x800648EC), ram, ctx);
            if (!ctx->r2) continue;
            ctx->r4 = extend(current());
            ctx->r5 = extend(point);
            if (!best) {
                best = ctx->r4;
                invoke(revision(0x80064E78,0x80064EC8), ram, ctx);
                height = ctx->r2;
            } else {
                invoke(revision(0x80064E78,0x80064EC8), ram, ctx);
                const auto y = mem.u32(point + 4);
                ctx->r3 = extend(height_error(ctx->r2, y));
                if (int32_t(ctx->r3) < height_error(height, y)) {
                    best = current();
                    height = ctx->r2;
                }
            }
        } while (++index < mem.u32(mesh));
    }
    ctx->r2 = extend(best);
}

void trace_walk_segment(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 88, 48, 8};
    const auto stack = frame.base;
    const Triangle face{uint32_t(ctx->r4)};
    const uint32_t selected = ctx->r5, from = ctx->r6, to = ctx->r7;
    const uint32_t delta = mem.u32(stack + 104), hit = mem.u32(stack + 108);
    const auto entry_edge = mem.u32(stack + 112);
    mem.put32(selected, face.base);
    gpr blocked = 0;
    for (unsigned edge = 0; edge < 3; ++edge) {
        if (edge > 0) ctx->r3 = !blocked && edge != entry_edge;
        if (blocked || edge == entry_edge || !heading_out(mem, *ctx, face, edge, delta)) continue;
        if (!cross_edge(mem, *ctx, face, edge, mem.f32(from), from, to, stack + 40, stack + 44)) continue;
        const auto next = mem.s16(face.neighbor(edge));
        ctx->r3 = extend(next);
        ctx->r5 = extend(selected);
        if (next == -1) {
            // Leave one unit of clearance from an impassable edge.
            for (unsigned axis : {0u,8u}) {
                ctx->f0.fl = mem.f32(stack + 40 + axis/2) + mem.f32(face.normal(edge) + axis/2);
                mem.putf(hit + axis, ctx->f0.fl);
            }
            mem.put32(selected, face.base);
            blocked = 1;
        } else {
            ctx->r4 = extend(mem.u32(triangle_list) + next * triangle_stride);
            ctx->r6 = extend(from);
            ctx->r7 = extend(to);
            mem.put32(stack + 16, delta);
            mem.put32(stack + 20, hit);
            ctx->r3 = extend(mem.s16(face.link(edge)));
            mem.put32(stack + 24, ctx->r3);
            invoke(revision(0x800660FC,0x8006614C), ram, ctx);
            blocked = ctx->r2;
        }
    }
    ctx->r2 = blocked;
}

void clip_walk_segment(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 104, 96, 1};
    const auto stack = frame.base;
    const auto end = mem.u32(stack + 120);
    const auto list = mem.u32(ctx->r4 + 4);
    const auto from = stack + 64, to = stack + 80, delta = stack + 48, hit = stack + 32;
    const Vec3f start{float(mem.s32(ctx->r7)), 0, float(mem.s32(ctx->r7 + 8))};
    const Vec3f finish{float(mem.s32(end)), 0, float(mem.s32(end + 8))};
    store(mem, from, start);
    store(mem, to, finish);
    ctx->f0.fl = finish.z;
    mem.put32(triangle_list, list);
    store(mem, delta, Vec3f{finish.x - start.x, 0, finish.z - start.z});
    ctx->r4 = ctx->r5;
    ctx->r5 = ctx->r6;
    ctx->r6 = extend(from);
    ctx->r7 = extend(to);
    mem.put32(stack + 16, delta);
    mem.put32(stack + 20, hit);
    mem.put32(stack + 24, -1);
    invoke(revision(0x800660FC,0x8006614C), ram, ctx);
    ctx->r3 = ctx->r2;
    if (ctx->r2) {
        ctx->f0.fl = mem.f32(hit);
        mem.put32(end + 4, 0);
        mem.put32(end, truncate_word(ctx->f0.fl));
        ctx->f0.fl = mem.f32(hit + 8);
        mem.put32(end + 8, truncate_word(ctx->f0.fl));
    }
}

void separate_from_walls(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 112, 88, 3, 104, 1};
    const Triangle face{uint32_t(ctx->r5)};
    const uint32_t point = ctx->r6, destination = ctx->r7;
    const auto hit = frame.base + 40, center = frame.base + 56, probe = frame.base + 72;
    const float radius = float(mem.s32(frame.base + 128));
    const float input_x = float(mem.s32(point)), input_z = float(mem.s32(point + 8));
    mem.putf(center, input_x);
    mem.putf(center + 8, input_z);
    for (unsigned edge = 0; edge < 3; ++edge) {
        ctx->r3 = extend(mem.s16(face.neighbor(edge)));
        ctx->r2 = extend(-1);
        if (int32_t(ctx->r3) != -1) continue;
        const float x = edge == 0 ? input_x : mem.f32(center);
        const float z = edge == 0 ? input_z : mem.f32(center + 8);
        mem.putf(probe, x + -mem.f32(face.normal(edge)) * radius);
        mem.putf(probe + 8, z + -mem.f32(face.normal(edge) + 4) * radius);
        const bool crossed = cross_edge(mem, *ctx, face, edge, x, center, probe, hit, hit + 8);
        ctx->r4 = extend(hit);
        if (!crossed) continue;
        ctx->r5 = extend(center);
        invoke(revision(0x800638B8,0x80063908), ram, ctx);
        const float overlap = radius - ctx->f0.fl;
        for (unsigned offset : {0u, 8u}) {
            const float normal = mem.f32(face.normal(edge) + offset / 2);
            const float component = mem.f32(center + offset);
            mem.putf(center + offset, (component + normal * overlap) + (normal + normal));
        }
    }
    for (unsigned axis : {0u, 8u}) {
        ctx->f0.fl = mem.f32(center + axis);
        mem.put32(destination + axis, truncate_word(ctx->f0.fl));
    }
}

namespace {

constexpr std::array<uint32_t,3> boundary_tests{
    revision(0x800645A8,0x800645F8), revision(0x80064684,0x800646D4), revision(0x80064760,0x800647B0)};

// Each attempt may slide along the current wall, encounter a nearby wall
// in an adjacent triangle, or cross a link into a different triangle.
struct Walk {
    Memory mem;
    recomp_context& cpu;
    uint32_t stack, movement, velocity, start, target;
    Triangle origin, face;
    float radius, bounce;
    int last_wall = -1, entry_edge = -1;
    unsigned slides = 0;

    Walk(Memory memory, recomp_context& context, uint32_t first, float clearance, float elasticity)
        : mem(memory), cpu(context), stack(cpu.r29), movement(stack + 40), velocity(stack + 56),
          start(stack + 104), target(stack + 120), origin{first}, face{first},
          radius(clearance), bounce(elasticity) {}

    void update_target() {
        const float x = mem.f32(start) + mem.f32(movement);
        cpu.f0.fl = mem.f32(movement + 8);
        const float z = mem.f32(start + 8) + cpu.f0.fl;
        mem.putf(target, x);
        mem.putf(target + 8, z);
    }

    bool slide_here() {
        for (unsigned edge = 0; edge < 3; ++edge) {
            if (int(edge) == last_wall || mem.s16(face.neighbor(edge)) != -1) continue;
            if (!heading_out(mem, cpu, face, edge, movement)) continue;
            cpu.r4 = extend(face.base);
            cpu.r5 = extend(mem.u32(stack + 180));
            cpu.r6 = extend(mem.u32(stack + 188));
            cpu.r7 = extend(mem.u32(stack + 196));
            const auto normal = mem.u32(stack + 204);
            mem.putf(stack + 20, radius);
            mem.put32(stack + 16, normal);
            invoke(boundary_tests[edge], mem.ram, &cpu);
            if (!cpu.r2) continue;

            cpu.r4 = extend(mem.u32(stack + 180));
            cpu.r5 = extend(mem.u32(stack + 188));
            cpu.r6 = extend(mem.u32(stack + 196));
            cpu.r7 = extend(mem.u32(stack + 204));
            mem.put32(stack + 16, movement);
            mem.put32(stack + 20, velocity);
            mem.putf(stack + 24, bounce);
            mem.put32(stack + 28, slides);
            invoke(revision(0x80064F40,0x80064F90), mem.ram, &cpu);
            update_target();
            last_wall = int(edge);
            return true;
        }
        return false;
    }

    bool slide_next_door() {
        // Straight boundaries take precedence over rounded end caps.
        for (auto resolver : {revision(0x80065114,0x80065164), revision(0x80065490,0x800654E0)}) {
            for (unsigned edge = 0; edge < 3; ++edge) {
                if (mem.s16(face.link(edge)) == -1) continue;
                const auto index = mem.s16(face.neighbor(edge));
                const auto base = mem.u32(triangle_list);
                cpu.r4 = extend(face.base);
                cpu.r5 = extend(base + index * triangle_stride);
                cpu.r6 = extend(start);
                cpu.r7 = extend(target);
                mem.put32(stack + 16, movement);
                mem.put32(stack + 20, velocity);
                mem.putf(stack + 24, radius);
                mem.putf(stack + 28, bounce);
                mem.put32(stack + 32, slides);
                mem.put32(stack + 36, 0);
                invoke(resolver, mem.ram, &cpu);
                if (cpu.r2) {
                    last_wall = -1;
                    return true;
                }
            }
        }
        return false;
    }

    bool crossed_link() {
        cpu.r4 = extend(face.base);
        cpu.r5 = extend(target);
        invoke(revision(0x80064968,0x800649B8), mem.ram, &cpu);
        if (cpu.r2) return false;
        for (unsigned edge = 0; edge < 3; ++edge) {
            if (int(edge) == entry_edge || mem.s16(face.neighbor(edge)) == -1) continue;
            if (!cross_edge(mem, cpu, face, edge, mem.f32(start), start, target, stack + 136, stack + 140))
                continue;
            const auto next = mem.s16(face.neighbor(edge));
            entry_edge = mem.s16(face.link(edge));
            const auto adjacent = mem.u32(triangle_list) + next * triangle_stride;
            if (adjacent == face.base) return false;
            face.base = adjacent;
            return true;
        }
        return false;
    }

    void step() {
        if (slide_here() || slide_next_door()) {
            ++slides;
            if (face.base != origin.base) {
                face = origin;
                last_wall = entry_edge = -1;
            }
        } else {
            last_wall = -1;
            if (!crossed_link()) {
                mem.put32(mem.u32(stack + 148), face.base);
                mem.put32(stack + 172, 1);
            }
        }
    }
};

} // namespace

void move_on_triangle_mesh(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 264, 208, 9, 248, 2};
    const auto stack = frame.base;
    const uint32_t mesh = ctx->r4, first = ctx->r5;
    const auto clearance = mem.u32(stack + 288), elasticity = mem.u32(stack + 292);
    mem.put32(stack + 148, ctx->r6);
    mem.put32(stack + 156, ctx->r7);
    const auto list = mem.u32(mesh + 4);
    mem.put32(stack + 164, 0);
    mem.put32(triangle_list, list);
    constexpr auto two_to_32 = revision(0x80093F10,0x80093F70);
    auto as_unsigned = [&](uint32_t value, uint32_t constant) {
        const auto signed_value = int32_t(value);
        if (signed_value < 0) {
            ctx->f0.d = read_double(mem, constant);
            return float(double(signed_value) + ctx->f0.d);
        }
        return float(signed_value);
    };
    ctx->r3 = extend(elasticity);
    const float bounce = as_unsigned(elasticity, two_to_32) / unit;
    const float radius = as_unsigned(clearance, two_to_32 + 8);
    Walk walk{mem, *ctx, first, radius, bounce};
    mem.put32(mem.u32(stack + 148), first);
    const auto position = mem.u32(stack + 156);
    const Vec3f origin{float(mem.s32(position)), 0, float(mem.s32(position + 8))};
    store(mem, walk.start, origin);
    // Truncate Q12 input to whole units before resolving motion. Both the
    // displacement and the velocity scratch vector start with this value.
    auto component = [&](unsigned offset) {
        return float(mem.s32(mem.u32(stack + 280) + offset) / unit);
    };
    const Vec3f delta{component(0), 0, component(8)};
    store(mem, walk.movement, delta);
    ctx->f0.fl = component(0);
    mem.putf(walk.velocity, ctx->f0.fl);
    mem.put32(walk.velocity + 4, 0);
    ctx->f0.fl = component(8);
    mem.putf(walk.velocity + 8, ctx->f0.fl);
    store(mem, walk.target, Vec3f{origin.x + delta.x, 0, origin.z + delta.z});
    mem.put32(mem.u32(stack + 148), first);
    ctx->r2 = 0;
    if (!first) return;

    mem.put32(stack + 180, walk.start);
    mem.put32(stack + 188, walk.target);
    mem.put32(stack + 196, stack + 88);
    mem.put32(stack + 172, 0);
    mem.put32(stack + 204, stack + 72);
    bool settled;
    do {
        walk.step();
        mem.put32(stack + 164, mem.u32(stack + 164) + 1);
        settled = mem.u32(stack + 172) != 0;
        ctx->r3 = mem.s32(stack + 164) < 20;
    } while (!settled && ctx->r3);
    if (mem.u32(stack + 172)) {
        walk.update_target();
    } else {
        // A cyclic mesh or repeated collision reached the search limit.
        mem.put32(mem.u32(stack + 148), first);
        mem.putf(walk.target, mem.f32(walk.start));
        mem.putf(walk.target + 8, mem.f32(walk.start + 8));
    }

    for (unsigned axis : {0u, 8u}) {
        const auto original = mem.u32(stack + 156);
        const float change = mem.f32(walk.target + axis) - float(mem.s32(original + axis));
        const auto output = mem.u32(stack + 280);
        if (!axis) mem.put32(output + 4, 0);
        mem.put32(output + axis, truncate_word(change * unit));
    }
    ctx->f0.fl = mem.f32(walk.velocity) * unit;
    const auto output_velocity = mem.u32(stack + 284);
    mem.put32(output_velocity + 4, 0);
    mem.put32(output_velocity, truncate_word(ctx->f0.fl));
    ctx->f0.fl = mem.f32(walk.velocity + 8) * unit;
    mem.put32(output_velocity + 8, truncate_word(ctx->f0.fl));
    ctx->r2 = walk.slides != 0;
}

} // namespace recovered
