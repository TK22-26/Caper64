#include "geometry.h"

namespace recovered {
using namespace geometry;
namespace {

uint32_t magnitude(uint32_t value) {
    return int32_t(value) < 0 ? 0u - value : value;
}

float length_squared(Vec3f v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

void return_length(recomp_context& cpu, Vec3i delta) {
    cpu.f12.fl = length_squared(as_float(delta));
    cpu.f0.u32l = truncate_word(std::sqrt(cpu.f12.fl));
    cpu.r2 = extend(cpu.f0.u32l);
}

// The compiled game calls its library square root only on an unordered
// hardware result. The normal path stays single precision throughout.
float checked_root(Memory mem, recomp_context& cpu, uint32_t frame) {
    const float length = std::sqrt(cpu.f12.fl);
    if (!std::isnan(length)) return length;
    const auto saved_stack = cpu.r29;
    cpu.r29 = extend(frame);
    invoke(revision(0x800761F0, 0x80076240), mem.ram, &cpu);
    cpu.r29 = saved_stack;
    return cpu.f0.fl;
}

void float_distance(Memory mem, recomp_context& cpu, bool include_y) {
    const uint32_t frame = cpu.r29 - 40;
    mem.put32(frame + 32, cpu.r31);
    const uint32_t from = cpu.r4, to = cpu.r5;
    const float dx = mem.f32(from) - mem.f32(to);
    mem.putf(frame + 16, dx);
    float squared = dx * dx;
    if (include_y) {
        const float dy = mem.f32(from + 4) - mem.f32(to + 4);
        mem.putf(frame + 20, dy);
        squared += dy * dy;
    }
    const float dz = mem.f32(from + 8) - mem.f32(to + 8);
    mem.putf(frame + 24, dz);
    cpu.f12.fl = squared + dz * dz;
    cpu.f0.fl = checked_root(mem, cpu, frame);
    cpu.r31 = extend(mem.u32(frame + 32));
}

enum class Encoding { integer_q12, floating_point };

void normalize(Memory mem, recomp_context& cpu, Encoding encoding) {
    const uint32_t src = cpu.r4, dest = cpu.r5;
    const uint32_t frame = cpu.r29 - 48;
    mem.put32(frame + 16, cpu.r16);
    mem.put32(frame + 20, cpu.r31);
    preserve_double(mem, frame + 40, cpu.f24);
    preserve_double(mem, frame + 32, cpu.f22);
    preserve_double(mem, frame + 24, cpu.f20);

    const bool fixed = encoding == Encoding::integer_q12;
    auto restore = [&] {
        cpu.r31 = extend(mem.u32(frame + 20));
        cpu.r16 = extend(mem.u32(frame + 16));
        cpu.f24.d = read_double(mem, frame + 40);
        cpu.f22.d = read_double(mem, frame + 32);
        cpu.f20.d = read_double(mem, frame + 24);
    };
    Vec3f v;
    if (fixed) {
        const auto input = integer_vector(mem, src);
        v = as_float(input);
        cpu.r5 = extend(input.x);
    } else {
        v = float_vector(mem, src);
    }
    cpu.r16 = extend(dest);
    cpu.r3 = v.y == 0;
    cpu.r2 = v.x == 0 && v.y == 0;
    if (cpu.r2 && v.z == 0) {
        // Copy all three words, including any signed floating zeros.
        mem.put32(dest, fixed ? uint32_t(cpu.r5) : std::bit_cast<uint32_t>(v.x));
        mem.put32(dest + 4, mem.u32(src + 4));
        mem.put32(dest + 8, mem.u32(src + 8));
        cpu.f0.fl = v.z;
        if (fixed) cpu.r2 = 0;
        restore();
        return;
    }

    // The reciprocal is evaluated in double precision, then rounded once
    // before multiplying each component. Q12 conversion comes last.
    cpu.f12.fl = length_squared(v);
    const float length = checked_root(mem, cpu, frame);
    const uint32_t one = revision(0x80093DD8, 0x80093E38) + (fixed ? 0 : 8);
    cpu.f0.d = read_double(mem, one) / double(length);
    const float scale = float(cpu.f0.d);
    Vec3f normalized{v.x * scale, v.y * scale, v.z * scale};
    if (fixed) {
        normalized = {normalized.x * unit, normalized.y * unit, normalized.z * unit};
        store(mem, dest, Vec3i{truncate_word(normalized.x), truncate_word(normalized.y),
                              truncate_word(normalized.z)});
    } else {
        store(mem, dest, normalized);
    }
    cpu.f0.fl = normalized.z;
    restore();
}

float project_xz(Memory mem, uint32_t coefficients, uint32_t point) {
    const float x = float(mem.s32(point)), z = float(mem.s32(point + 8));
    const Vec3f plane = float_vector(mem, coefficients);
    return plane.x * x - plane.y * z - plane.z;
}

} // namespace

void sine_q12(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    ctx->r4 = angle_offset(ctx->r4);
    ctx->r2 = extend(mem.s16(trig_table + ctx->r4));
}

void cosine_q12(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    ctx->r4 = angle_offset(ctx->r4);
    ctx->r2 = extend(mem.s16(trig_table + ctx->r4 + 2));
}

void arcsine_q12(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const bool negative = int16_t(ctx->r4) < 0;
    uint32_t index = negative ? 0u - uint32_t(ctx->r4) : uint32_t(ctx->r4);
    if (int16_t(index) > unit) index = unit;
    ctx->r3 = extend(index);
    const int32_t angle = mem.s16(arcsine_table + 2 * int16_t(index));
    ctx->r2 = extend(int16_t(negative ? -angle : angle));
}

void scale_by_fraction(uint8_t*, recomp_context* ctx) {
    const uint32_t value = ctx->r4, numerator = ctx->r5, denominator = ctx->r6;
    if (numerator == denominator) {
        ctx->r2 = ctx->r4;
        return;
    }
    const bool negative = int32_t(value ^ numerator ^ denominator) < 0;
    const uint32_t divisor = magnitude(denominator);
    uint32_t remainder = magnitude(numerator);
    uint32_t quotient = 0;
    // The original forms a Q0.32 fraction *before* scaling. Retain its
    // word-size restoring division for out-of-range and zero divisors.
    for (int bit = 0; bit < 32; ++bit) {
        quotient <<= 1;
        remainder <<= 1;
        const uint32_t difference = remainder - divisor;
        if (int32_t(difference) >= 0) {
            quotient |= 1;
            remainder = difference;
        }
    }
    const uint32_t scaled = (uint64_t(magnitude(value)) * quotient) >> 32;
    ctx->r2 = extend(negative ? 0u - scaled : scaled);
    ctx->r4 = extend(magnitude(value));
    ctx->r5 = extend(remainder);
    ctx->r6 = extend(divisor);
    ctx->r7 = 0;
}

void length_int3(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    mem.put32(ctx->r29 - 8, ctx->r31);
    return_length(*ctx, integer_vector(mem, ctx->r4));
    ctx->r31 = extend(mem.u32(ctx->r29 - 8));
}

void distance_int3(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    mem.put32(ctx->r29 - 8, ctx->r31);
    const uint32_t from = ctx->r4, to = ctx->r5;
    const auto delta = [&](uint32_t offset) {
        return int32_t(mem.u32(from + offset) - mem.u32(to + offset));
    };
    const Vec3i difference{delta(0), delta(4), delta(8)};
    store(mem, ctx->r29 - 24, difference);
    ctx->r3 = extend(difference.z);
    return_length(*ctx, difference);
    ctx->r31 = extend(mem.u32(ctx->r29 - 8));
}

void distance_float3(uint8_t* ram, recomp_context* ctx) {
    float_distance({ram, __func__}, *ctx, true);
}

void distance_xz(uint8_t* ram, recomp_context* ctx) {
    float_distance({ram, __func__}, *ctx, false);
}

void normalize_q12(uint8_t* ram, recomp_context* ctx) {
    normalize({ram, __func__}, *ctx, Encoding::integer_q12);
}

void normalize_float3(uint8_t* ram, recomp_context* ctx) {
    normalize({ram, __func__}, *ctx, Encoding::floating_point);
}

void clockwise_or_collinear(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const float ax = ctx->f12.fl, ay = ctx->f14.fl;
    const float bx = std::bit_cast<float>(uint32_t(ctx->r6));
    const float by = std::bit_cast<float>(uint32_t(ctx->r7));
    const float cx = mem.f32(ctx->r29 + 16), cy = mem.f32(ctx->r29 + 20);
    ctx->f0.d = double((cy - ay) * (bx - ax) - (cx - ax) * (by - ay));
    ctx->r2 = ctx->f0.d <= 0.0;
}

void plane_height(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    ctx->f0.fl = project_xz(mem, ctx->r4 + 76, ctx->r5);
    ctx->r2 = extend(truncate_word(ctx->f0.fl));
}

void project_plane_xz(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    for (int component : {0, 8}) {
        const uint32_t row = ctx->r4 + (component == 0 ? 88 : 100);
        ctx->f0.fl = project_xz(mem, row, ctx->r5);
        ctx->r2 = extend(int16_t(truncate_word(ctx->f0.fl)));
        mem.put32(ctx->r6 + component, ctx->r2);
    }
}

} // namespace recovered
