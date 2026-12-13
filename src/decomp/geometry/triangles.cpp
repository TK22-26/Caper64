#include "geometry.h"

namespace recovered {
using namespace geometry;
namespace {

enum class Collision { edge, caps, both };

void test_edge(Memory mem, recomp_context& cpu, unsigned edge, Collision mode) {
    const bool both = mode == Collision::both;
    const Triangle face{uint32_t(cpu.r4)};
    const auto start = cpu.r5, end = cpu.r6, hit = cpu.r7;
    SavedFrame frame{mem, cpu, both ? 96u : 72u, 64, both ? 5u : 0u, 88, both ? 1u : 0u};
    const auto normal = mem.u32(frame.base + frame.bytes + 16);
    const auto radius = mem.f32(frame.base + frame.bytes + 20);
    mem.putf(normal, mem.f32(face.normal(edge)));
    mem.put32(normal + 4, 0);
    mem.putf(normal + 8, mem.f32(face.normal(edge) + 4));

    const auto a = frame.base + 32, b = frame.base + 48;
    auto copy_xz = [&](uint32_t output, uint32_t vertex) {
        mem.putf(output, mem.f32(vertex));
        cpu.f0.fl = mem.f32(vertex + 8);
        mem.putf(output + 8, cpu.f0.fl);
    };
    copy_xz(a, face.vertex(edge));
    copy_xz(b, face.vertex(edge + 1));

    auto test = [&](uint32_t routine) {
        cpu.r4 = start;
        cpu.r5 = end;
        cpu.r6 = extend(a);
        cpu.r7 = extend(b);
        mem.put32(frame.base + 16, normal);
        mem.put32(frame.base + 20, hit);
        mem.putf(frame.base + 24, radius);
        invoke(routine, mem.ram, &cpu);
    };
    if (mode != Collision::caps) {
        test(revision(0x80063AF8, 0x80063B48));
        if (!both) return;
        if (cpu.r2) {
            cpu.r2 = 1;
            return;
        }
    }
    test(revision(0x80063CC8, 0x80063D18));
}

void pass_position(Memory mem, recomp_context& cpu, uint32_t point, bool integer = false) {
    for (uint32_t component : {0u, 8u}) {
        const auto source = point + component;
        cpu.f0.fl = integer ? float(mem.s32(source)) : mem.f32(source);
        mem.putf(cpu.r29 + 16 + component / 2, cpu.f0.fl);
    }
}

void test_side(Memory mem, recomp_context& cpu, uint32_t a, uint32_t b) {
    cpu.f12.fl = mem.f32(a);
    cpu.f14.fl = mem.f32(a + 8);
    cpu.r6 = extend(mem.u32(b));
    cpu.r7 = extend(mem.u32(b + 8));
    invoke(revision(0x8006483C, 0x8006488C), mem.ram, &cpu);
}

void contains(Memory mem, recomp_context& cpu, bool integer) {
    const Triangle face{uint32_t(cpu.r4)};
    const auto point = uint32_t(cpu.r5);
    SavedFrame frame{mem, cpu, 40, 24, 2};
    for (unsigned edge = 0; edge < 3; ++edge) {
        pass_position(mem, cpu, point, integer);
        test_side(mem, cpu, face.vertex(edge), face.vertex(edge + 1));
        if (!cpu.r2) return;
    }
    cpu.r2 = 1;
}

} // namespace

void intersect_edge_ab(uint8_t* ram, recomp_context* ctx) {
    test_edge({ram, __func__}, *ctx, 0, Collision::edge);
}

void intersect_edge_bc(uint8_t* ram, recomp_context* ctx) {
    test_edge({ram, __func__}, *ctx, 1, Collision::edge);
}

void intersect_edge_ca(uint8_t* ram, recomp_context* ctx) {
    test_edge({ram, __func__}, *ctx, 2, Collision::edge);
}

void intersect_caps_ab(uint8_t* ram, recomp_context* ctx) {
    test_edge({ram, __func__}, *ctx, 0, Collision::caps);
}

void intersect_caps_bc(uint8_t* ram, recomp_context* ctx) {
    test_edge({ram, __func__}, *ctx, 1, Collision::caps);
}

void intersect_caps_ca(uint8_t* ram, recomp_context* ctx) {
    test_edge({ram, __func__}, *ctx, 2, Collision::caps);
}

void intersect_boundary_ab(uint8_t* ram, recomp_context* ctx) {
    test_edge({ram, __func__}, *ctx, 0, Collision::both);
}

void intersect_boundary_bc(uint8_t* ram, recomp_context* ctx) {
    test_edge({ram, __func__}, *ctx, 1, Collision::both);
}

void intersect_boundary_ca(uint8_t* ram, recomp_context* ctx) {
    test_edge({ram, __func__}, *ctx, 2, Collision::both);
}

void contains_int_xz(uint8_t* ram, recomp_context* ctx) {
    contains({ram, __func__}, *ctx, true);
}

void contains_float_xz(uint8_t* ram, recomp_context* ctx) {
    contains({ram, __func__}, *ctx, false);
}

void inside_boundary_xz(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Triangle face{uint32_t(ctx->r4)};
    const uint32_t point = ctx->r5;
    const float radius = std::bit_cast<float>(uint32_t(ctx->r6));
    SavedFrame frame{mem, *ctx, 48, 24, 3, 40, 1};
    invoke(revision(0x80064968, 0x800649B8), ram, ctx);
    ctx->r3 = ctx->r2;
    for (unsigned edge = 0; edge < 3 && ctx->r3; ++edge) {
        const auto neighbor = mem.s16(face.neighbor(edge));
        if (neighbor != -1) continue;
        const float dx = mem.f32(face.normal(edge)) * radius;
        const float dz = mem.f32(face.normal(edge) + 4) * radius;
        const uint32_t a = face.vertex(edge), b = face.vertex(edge + 1);
        ctx->f12.fl = mem.f32(a) + dx;
        ctx->f14.fl = mem.f32(a + 8) + dz;
        ctx->r6 = extend(std::bit_cast<uint32_t>(mem.f32(b) + dx));
        ctx->r7 = extend(std::bit_cast<uint32_t>(mem.f32(b + 8) + dz));
        pass_position(mem, *ctx, point);
        invoke(revision(0x8006483C, 0x8006488C), ram, ctx);
        ctx->r3 = ctx->r2;
    }
    ctx->r2 = ctx->r3;
}

void clears_boundary_vertices(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Triangle face{uint32_t(ctx->r4)};
    const uint32_t point = ctx->r5;
    const float radius = std::bit_cast<float>(uint32_t(ctx->r6));
    SavedFrame frame{mem, *ctx, 80, 56, 3, 72, 1};
    mem.put32(point + 4, 0);
    invoke(revision(0x80064968, 0x800649B8), ram, ctx);
    auto accepted = ctx->r2;
    for (unsigned edge = 0; edge < 3 && accepted; ++edge) {
        ctx->r3 = extend(mem.s16(face.neighbor(edge)));
        if (int32_t(ctx->r3) != -1) continue;
        ctx->f0.fl = mem.f32(face.normal(edge));

        // The closing edge is stored A,C but tested C,A for its winding.
        const uint32_t first = face.vertex(edge == 2 ? 0 : edge);
        const uint32_t last = face.vertex(edge == 2 ? 2 : edge + 1);
        const uint32_t a = frame.base + 24, b = frame.base + 40;
        auto offset_point = [&](uint32_t dest, uint32_t vertex, float nx) {
            mem.put32(dest + 4, 0);
            mem.putf(dest, mem.f32(vertex) + nx * radius);
            mem.putf(dest + 8, mem.f32(vertex + 8) + mem.f32(face.normal(edge) + 4) * radius);
        };
        offset_point(a, first, ctx->f0.fl);
        offset_point(b, last, mem.f32(face.normal(edge)));
        pass_position(mem, *ctx, point);
        test_side(mem, *ctx, edge == 2 ? b : a, edge == 2 ? a : b);
        accepted = ctx->r2;
        if (edge < 2) ctx->r4 = extend(first);
        if (accepted) continue;
        auto clears = [&](uint32_t vertex) {
            ctx->r4 = extend(vertex);
            ctx->r5 = extend(point);
            invoke(revision(0x800638B8, 0x80063908), ram, ctx);
            return radius <= ctx->f0.fl;
        };
        accepted = clears(first) && clears(last);
        ctx->r4 = extend(last);
    }
    ctx->r2 = accepted;
}

void load_triangle_mesh(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    preserve_double(mem, ctx->r29 - 8, ctx->f20);
    const uint32_t mesh = ctx->r4;
    const uint32_t triangles = mem.u32(mesh + 4) + mesh;
    const uint32_t links = mem.u32(mesh + 20) + mesh;
    const uint32_t count = mem.u32(mesh);
    mem.put32(mesh + 4, triangles);
    const uint32_t table = mem.u32(mesh + 12) + mesh;
    const auto list = mem.u32(mesh + 4);
    mem.put32(mesh + 20, links);
    mem.put32(mesh + 12, table);
    mem.put32(triangle_list, list);
    ctx->r2 = extend(table);
    ctx->r3 = extend(links);
    if (count) {
        uint32_t index = 0;
        do {
            const auto face = mem.u32(triangle_list) + index * triangle_stride;
            ctx->r3 = extend(face);
            // Nine integer coordinates, three Q20 XZ normals, and three
            // groups of Q15 coefficients for height and plane projection.
            auto unpack = [&](unsigned first, unsigned end, float divisor) {
                for (unsigned offset = first; offset < end; offset += 4) {
                    ctx->f0.fl = float(mem.s32(face + offset)) / divisor;
                    mem.putf(face + offset, ctx->f0.fl);
                    if (offset == 84) ctx->f12.fl = ctx->f0.fl;
                    if (offset == 56) ctx->f14.fl = ctx->f0.fl;
                }
            };
            unpack(16, 52, 1.0f);
            unpack(52, 76, 1048576.0f);
            unpack(76, 112, 32768.0f);
            const auto extra = mem.u32(face + 116);
            if (extra) mem.put32(face + 116, extra + mesh);
        } while (++index < mem.u32(mesh));
        ctx->r2 = 0;
    }
    ctx->f20.d = read_double(mem, ctx->r29 - 8);
}

void slide_along_boundary(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t from = ctx->r4, to = ctx->r5, hit = ctx->r6, normal = ctx->r7;
    const uint32_t frame = ctx->r29 - 32;
    const auto movement = mem.u32(frame + 48), velocity = mem.u32(frame + 52);
    const auto restitution = mem.f32(frame + 56);
    const int32_t iteration = mem.s32(frame + 60);
    const float contact_x = mem.f32(hit) + mem.f32(normal);
    const float contact_z = mem.f32(hit + 8) + mem.f32(normal + 8);
    mem.putf(frame + 16, contact_x);
    mem.putf(frame + 24, contact_z);
    const float remaining_x = mem.f32(to) - contact_x, remaining_z = mem.f32(to + 8) - contact_z;
    mem.putf(frame, remaining_x);
    mem.putf(frame + 8, remaining_z);
    ctx->f14.fl = remaining_x;
    ctx->f12.fl = contact_x - mem.f32(from);
    mem.putf(frame + 16, ctx->f12.fl);
    mem.putf(frame + 24, contact_z - mem.f32(from + 8));
    // After four attempts stop at the contact point to prevent repeated
    // tangential motion from trapping the actor against a corner.
    if (iteration < 4) {
        const float nx = mem.f32(normal), nz = mem.f32(normal + 8);
        const float into = nx * remaining_x + nz * remaining_z;
        mem.putf(movement, ctx->f12.fl + (remaining_x - nx * into));
        const float slide_z = mem.f32(frame + 8) - nz * into;
        mem.putf(movement + 8, mem.f32(frame + 24) + slide_z);
    } else {
        mem.putf(movement, ctx->f12.fl);
        mem.putf(movement + 8, mem.f32(frame + 24));
    }
    for (unsigned offset : {0u, 8u}) {
        const float component = mem.f32(movement + offset);
        mem.putf(movement + offset, component < 0 ? component - 0.5f : component + 0.5f);
    }
    const auto x = truncate_word(mem.f32(movement)), z = truncate_word(mem.f32(movement + 8));
    mem.putf(movement, float(x));
    mem.putf(movement + 8, float(z));
    ctx->r2 = extend(z);
    const float vx = mem.f32(velocity), vz = mem.f32(velocity + 8);
    mem.putf(frame, vx);
    mem.putf(frame + 8, vz);
    const float nx = mem.f32(normal), nz = mem.f32(normal + 8);
    ctx->f0.fl = nz * vz;
    const float into = nx * vx + ctx->f0.fl;
    const float push_x = nx * into, push_z = nz * into;
    mem.putf(velocity, (vx - push_x) - push_x * restitution);
    mem.putf(velocity + 8, (vz - push_z) - push_z * restitution);
}

namespace {

constexpr std::array<uint32_t, 3> edge_routines{
    revision(0x80064308,0x80064358), revision(0x80064378,0x800643C8), revision(0x800643E8,0x80064438)};
constexpr std::array<uint32_t, 3> cap_routines{
    revision(0x80064458,0x800644A8), revision(0x800644C8,0x80064518), revision(0x80064538,0x80064588)};

void resolve_adjacent(Memory mem, recomp_context& cpu, bool caps) {
    const auto origin = cpu.r4;
    const Triangle face{uint32_t(cpu.r5)};
    const uint32_t from = cpu.r6, to = cpu.r7;
    SavedFrame frame{mem, cpu, 128, 72, 9, 112, 2};
    const auto stack = frame.base;
    const auto movement = mem.u32(stack + 144);
    const float radius = mem.f32(stack + 152), bounce = mem.f32(stack + 156);
    const auto depth = mem.u32(stack + 164);
    const auto normal = stack + 40, hit = stack + 56;
    bool resolved = false;
    for (unsigned edge = 0; edge < 3; ++edge) {
        if (mem.s16(face.neighbor(edge)) != -1) continue;
        const auto nx = mem.f32(face.normal(edge)), nz = mem.f32(face.normal(edge) + 4);
        const float into = mem.f32(movement) * nx + mem.f32(movement + 8) * nz;
        cpu.f0.fl = 0.0f;
        if (!(into < 0)) continue;
        cpu.r4 = extend(face.base);
        cpu.r5 = extend(from);
        cpu.r6 = extend(to);
        cpu.r7 = extend(hit);
        mem.put32(stack + 16, normal);
        mem.putf(stack + 20, radius);
        invoke(caps ? cap_routines[edge] : edge_routines[edge], mem.ram, &cpu);
        if (!cpu.r2) continue;
        cpu.r4 = extend(from);
        cpu.r5 = extend(to);
        cpu.r6 = extend(hit);
        cpu.r7 = extend(normal);
        mem.put32(stack + 20, mem.u32(stack + 148));
        const auto iteration = mem.u32(stack + 160);
        mem.put32(stack + 16, movement);
        mem.putf(stack + 24, bounce);
        mem.put32(stack + 28, iteration);
        invoke(revision(0x80064F40,0x80064F90), mem.ram, &cpu);
        for (unsigned offset : {0u, 8u}) {
            cpu.f0.fl = mem.f32(from + offset) + mem.f32(movement + offset);
            mem.putf(to + offset, cpu.f0.fl);
        }
        resolved = true;
        break;
    }
    cpu.r3 = depth < 3;
    if (resolved || !cpu.r3) {
        cpu.r2 = resolved;
        return;
    }
    // Limit recursive searches to three links. A separate link mask
    // controls traversal, and the original face cannot be revisited.
    for (unsigned edge = 0; edge < 3; ++edge) {
        cpu.r3 = extend(mem.s16(face.link(edge)));
        if (int32_t(cpu.r3) == -1) continue;
        const int index = mem.s16(face.neighbor(edge));
        cpu.r3 = extend(index * triangle_stride);
        cpu.r5 = extend(mem.u32(triangle_list) + uint32_t(cpu.r3));
        if (cpu.r5 == origin) continue;
        cpu.r4 = origin;
        cpu.r6 = extend(from);
        cpu.r7 = extend(to);
        mem.put32(stack + 20, mem.u32(stack + 148));
        const auto iteration = mem.u32(stack + 160);
        mem.put32(stack + 16, movement);
        mem.putf(stack + 24, radius);
        mem.putf(stack + 28, bounce);
        mem.put32(stack + 36, depth + 1);
        mem.put32(stack + 32, iteration);
        invoke(caps ? revision(0x80065490,0x800654E0) : revision(0x80065114,0x80065164), mem.ram, &cpu);
        if (cpu.r2) return;
    }
    cpu.r2 = 0;
}

} // namespace

void resolve_adjacent_edges(uint8_t* ram, recomp_context* ctx) {
    resolve_adjacent({ram, __func__}, *ctx, false);
}

void resolve_adjacent_caps(uint8_t* ram, recomp_context* ctx) {
    resolve_adjacent({ram, __func__}, *ctx, true);
}

} // namespace recovered
