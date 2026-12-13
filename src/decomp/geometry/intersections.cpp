#include "geometry.h"

namespace recovered {
using namespace geometry;
namespace {

struct Point {
    float x, z;
};

Point xz(Memory mem, uint32_t address) {
    return {mem.f32(address), mem.f32(address + 8)};
}

Point operator-(Point left, Point right) {
    return {left.x - right.x, left.z - right.z};
}

float cross(Point a, Point b) {
    return a.x * b.z - a.z * b.x;
}

bool on_segment(float t) {
    return t >= 0.0f && t <= 1.0f;
}

enum class Crossing { two_segments, line_segment, offset_edge };

struct Intersection {
    Point direction;
    float fraction;
    bool hit;
};

// Intersect A + t(B - A) and C + u(D - C) in the XZ plane. Endpoints
// count as hits. Parallel and coincident lines both have no unique hit.
Intersection intersect(recomp_context& cpu, Point a, Point b, Point c, Point d, Crossing mode) {
    const auto motion = b - a, edge = d - c, offset = a - c;
    const float denominator = cross(motion, edge);
    cpu.r2 = 0;
    cpu.r3 = denominator != 0.0f;
    if (!cpu.r3) {
        if (mode == Crossing::two_segments) cpu.f0.fl = denominator;
        else if (mode == Crossing::offset_edge) cpu.f0.fl = motion.z * offset.x;
        else cpu.f0.fl = edge.z * motion.x;
        return {};
    }
    const float t = cross(edge, offset) / denominator;
    const float u = cross(motion, offset) / denominator;
    cpu.f0.fl = mode == Crossing::two_segments ? u : 1.0f;
    if (mode == Crossing::offset_edge) cpu.f14.fl = t;
    if (mode != Crossing::line_segment) {
        cpu.r3 = t >= 0;
        if (!on_segment(t)) return {};
    }
    cpu.r3 = u >= 0;
    cpu.r2 = on_segment(u);
    return {motion, t, bool(cpu.r2)};
}

void scalar_intersection(Memory mem, recomp_context& cpu, Crossing mode) {
    const uint32_t stack = cpu.r29;
    const auto frame = stack - (mode == Crossing::two_segments ? 8 : 16);
    if (mode == Crossing::line_segment) preserve_double(mem, frame + 8, cpu.f22);
    preserve_double(mem, frame, cpu.f20);
    const Point a{cpu.f12.fl, cpu.f14.fl};
    const Point b{std::bit_cast<float>(uint32_t(cpu.r6)), std::bit_cast<float>(uint32_t(cpu.r7))};
    const Point c{mem.f32(stack + 16), mem.f32(stack + 20)};
    const Point d{mem.f32(stack + 24), mem.f32(stack + 28)};
    cpu.r4 = extend(mem.u32(stack + 32));
    cpu.r5 = extend(mem.u32(stack + 36));
    auto hit = intersect(cpu, a, b, c, d, mode);
    if (hit.hit) {
        cpu.f0.fl = a.x + hit.fraction * hit.direction.x;
        mem.putf(cpu.r4, cpu.f0.fl);
        mem.putf(cpu.r5, a.z + hit.fraction * hit.direction.z);
    }
    if (mode == Crossing::line_segment) cpu.f22.d = read_double(mem, frame + 8);
    cpu.f20.d = read_double(mem, frame);
}

// A circle intersection may return a tangent or two fractions along the
// unbounded line. Choose the earliest one within the motion segment.
bool first_fraction(Memory mem, recomp_context& cpu, uint32_t roots, float& result) {
    cpu.r3 = cpu.r2;
    if (!cpu.r2) return false;
    const auto first = mem.f32(roots);
    if (cpu.r2 != 1 && on_segment(first)) {
        const auto second = mem.f32(roots + 4);
        if (on_segment(second)) {
            cpu.f0.fl = second;
            result = first < second ? first : second;
            return true;
        }
    }
    result = first;
    if (cpu.r2 != 1 && !on_segment(result)) result = mem.f32(roots + 4);
    cpu.f0.fl = result >= 0 ? 1.0f : 0.0f;
    return on_segment(result);
}

} // namespace

void segment_intersection(uint8_t* ram, recomp_context* ctx) {
    scalar_intersection({ram, __func__}, *ctx, Crossing::two_segments);
}

void line_segment_intersection(uint8_t* ram, recomp_context* ctx) {
    scalar_intersection({ram, __func__}, *ctx, Crossing::line_segment);
}

void offset_edge_intersection(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t frame = ctx->r29 - 32;
    const auto normal = mem.u32(frame + 48), output = mem.u32(frame + 52);
    const auto radius = mem.f32(frame + 56);
    // Push the edge out by the radius and extend both ends by one unit.
    // The normal is re-read for each component as in the original.
    auto endpoint = [&](uint32_t vertex, uint32_t scratch, bool start) {
        const float x = mem.f32(vertex) + mem.f32(normal) * radius;
        const float shifted_x = start ? x + mem.f32(normal + 8) : x - mem.f32(normal + 8);
        mem.putf(scratch, shifted_x);
        const float z = mem.f32(vertex + 8) + mem.f32(normal + 8) * radius;
        const float shifted_z = start ? z - mem.f32(normal) : z + mem.f32(normal);
        mem.putf(scratch + 8, shifted_z);
        return Point{shifted_x, shifted_z};
    };
    const Point c = endpoint(ctx->r6, frame, true);
    const Point d = endpoint(ctx->r7, frame + 16, false);
    const Point a = xz(mem, ctx->r4), b = xz(mem, ctx->r5);
    ctx->f12.fl = a.z;
    auto hit = intersect(*ctx, a, b, c, d, Crossing::offset_edge);
    if (hit.hit) {
        mem.put32(output + 4, 0);
        mem.putf(output, a.x + hit.fraction * hit.direction.x);
        const float end_z = mem.f32(ctx->r5 + 8), start_z = mem.f32(ctx->r4 + 8);
        ctx->f0.fl = hit.fraction * (end_z - start_z);
        mem.putf(output + 8, start_z + ctx->f0.fl);
    }
}

void line_circle_roots(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 88, 24, 2, 40, 6};
    const Point center = xz(mem, ctx->r6), a = xz(mem, ctx->r4), b = xz(mem, ctx->r5);
    const double radius = std::bit_cast<float>(uint32_t(ctx->r7));
    const auto first = mem.u32(frame.base + 104), second = mem.u32(frame.base + 108);
    const Point delta = b - a, offset = a - center;
    // Keep the original mixed precision. Only the constant coefficient
    // accumulates in double precision, including the expanded distance.
    const double x = a.x, z = a.z, cx = center.x, cz = center.z;
    const double dot = cx*x + cz*z;
    ctx->f0.d = radius * radius;
    const float constant = float(cx*cx + cz*cz + x*x + z*z - (dot + dot) - ctx->f0.d);
    const float projection = delta.x*offset.x + delta.z*offset.z;
    const float linear = projection + projection;
    const float quadratic = delta.x*delta.x + delta.z*delta.z;
    const float discriminant = linear*linear - (quadratic * 4.0f) * constant;
    ctx->f12.d = z;
    ctx->f14.fl = offset.x;
    ctx->r2 = 0;
    if (!(discriminant >= 0) || quadratic == 0) return;

    const float denominator = quadratic + quadratic;
    if (discriminant == 0) {
        ctx->f0.fl = -linear / denominator;
        mem.putf(first, ctx->f0.fl);
        mem.putf(second, 0.0f);
        ctx->r2 = 1;
    } else {
        const float root = std::sqrt(discriminant);
        mem.putf(first, (-linear - root) / denominator);
        ctx->f0.fl = (-linear + root) / denominator;
        mem.putf(second, ctx->f0.fl);
        ctx->r2 = 2;
    }
}

void edge_cap_intersection(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 80, 32, 7, 64, 2};
    const uint32_t from = ctx->r4, to = ctx->r5, ends[] = {uint32_t(ctx->r6), uint32_t(ctx->r7)};
    const auto normal = mem.u32(frame.base + 96), point = mem.u32(frame.base + 100);
    const auto radius = mem.u32(frame.base + 104);
    const auto roots = frame.base + 24;
    for (const auto center : ends) {
        ctx->r4 = extend(from);
        ctx->r5 = extend(to);
        ctx->r6 = extend(center);
        ctx->r7 = extend(radius);
        mem.put32(frame.base + 16, roots);
        mem.put32(frame.base + 20, roots + 4);
        invoke(revision(0x80063914, 0x80063964), ram, ctx);
        float fraction;
        if (!first_fraction(mem, *ctx, roots, fraction)) continue;

        auto interpolate = [&](unsigned offset) {
            const float end = mem.f32(to + offset), start = mem.f32(from + offset);
            return start + fraction * (end - start);
        };
        const auto x = interpolate(0);
        mem.put32(point + 4, 0);
        mem.putf(point, x);
        const auto z = interpolate(8);
        const auto hit_x = mem.f32(point);
        mem.putf(point + 8, z);
        ctx->f0.fl = hit_x - mem.f32(center);
        mem.put32(normal + 4, 0);
        mem.putf(normal, ctx->f0.fl);
        const auto hit_z = mem.f32(point + 8);
        ctx->f0.fl = mem.f32(center + 8);
        mem.putf(normal + 8, hit_z - ctx->f0.fl);
        ctx->r4 = ctx->r5 = extend(normal);
        invoke(revision(0x80056ACC, 0x80056B1C), ram, ctx);
        ctx->r2 = 1;
        return;
    }
    ctx->r2 = 0;
}

} // namespace recovered
