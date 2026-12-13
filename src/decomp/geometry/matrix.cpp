#include "geometry.h"

namespace recovered {
namespace {
using namespace geometry;

struct Basis {
    Vec3i x, y, z;
};

// CPU transforms use three dot-product rows at stride 16. Translation is
// stored separately at +48. The fourth component of each row is independent.
Basis load_basis(Memory memory, uint32_t matrix) {
    return {integer_vector(memory, matrix), integer_vector(memory, matrix + 16),
            integer_vector(memory, matrix + 32)};
}

void store_basis(Memory memory, uint32_t matrix, const Basis& basis) {
    store(memory, matrix, basis.x);
    store(memory, matrix + 16, basis.y);
    store(memory, matrix + 32, basis.z);
}

Basis transpose(const Basis& rows) {
    return {{rows.x.x, rows.y.x, rows.z.x}, {rows.x.y, rows.y.y, rows.z.y},
            {rows.x.z, rows.y.z, rows.z.z}};
}

int32_t dot(Vec3i row, Vec3i vector) {
    return int32_t(product(row.x, vector.x) + product(row.y, vector.y) +
                   product(row.z, vector.z));
}

Vec3i transform(const Basis& basis, Vec3i v, int32_t divisor) {
    return {dot(basis.x, v) / divisor, dot(basis.y, v) / divisor, dot(basis.z, v) / divisor};
}

// The wide path keeps 64 bits and shifts, so a negative fraction rounds
// down, unlike the 32-bit path which truncates toward zero.
uint64_t wide_dot(Vec3i row, Vec3i v, bool duplicate_middle_low = false) {
    const uint64_t x = int64_t(row.x) * v.x;
    uint64_t y = int64_t(row.y) * v.y;
    const uint64_t z = int64_t(row.z) * v.z;
    // The original affine composition reads LO twice for the middle term
    // of translation X. Keep this difference even when it changes the sign.
    if (duplicate_middle_low) y = uint64_t(uint32_t(y)) * 0x100000001ull;
    return x + y + z;
}

Vec3i wide_transform(const Basis& basis, Vec3i v, recomp_context& cpu,
                     const Vec3i* translation = nullptr) {
    const auto x = wide_dot(basis.x, v, translation != nullptr);
    const auto y = wide_dot(basis.y, v);
    const auto z = wide_dot(basis.z, v);
    const auto offset = translation ? *translation : Vec3i{};
    const Vec3i result{
        int32_t(uint32_t(x >> 12) + uint32_t(offset.x)),
        int32_t(uint32_t(y >> 12) + uint32_t(offset.y)),
        int32_t(uint32_t(z >> 12) + uint32_t(offset.z))
    };
    cpu.r2 = extend(result.z);
    cpu.r3 = extend(uint32_t(z >> 32) << 20);
    return result;
}

void multiply(Memory memory, recomp_context& cpu, bool affine) {
    const uint32_t left = cpu.r4, right = cpu.r5, output = cpu.r6;
    const std::array<gpr*,8> saved{&cpu.r16, &cpu.r17, &cpu.r18, &cpu.r19,
                                   &cpu.r20, &cpu.r21, &cpu.r22, &cpu.r23};
    for (unsigned i = 0; i < saved.size(); ++i)
        memory.put32(uint32_t(cpu.r29) - 4 * (i + 1), *saved[i]);

    // Each row observes a fresh right operand. All nine products finish
    // before writing the destination, so either operand may be overwritten.
    auto multiply_row = [&](uint32_t row) {
        const auto left_row = integer_vector(memory, left + row * 16);
        const auto columns = transpose(load_basis(memory, right));
        if (row == 2 && !affine) {
            const auto first = product(left_row.x, columns.z.x);
            cpu.r2 = extend(first);
            cpu.r3 = extend(first + product(left_row.y, columns.z.y));
        }
        return transform(columns, left_row, unit);
    };
    const Basis result{multiply_row(0), multiply_row(1), multiply_row(2)};
    store_basis(memory, output, result);
    if (affine) {
        // The basis is read again after the write. Composition into the
        // left operand therefore uses the newly composed basis here.
        const auto basis = load_basis(memory, left);
        const auto origin = integer_vector(memory, left + 48);
        const auto shift = integer_vector(memory, right + 48);
        store(memory, output + 48, wide_transform(basis, shift, cpu, &origin));
    }
    for (unsigned i = 0; i < saved.size(); ++i)
        *saved[i] = extend(memory.u32(uint32_t(cpu.r29) - 4 * (i + 1)));
}

// The RSP reads the integer half of all sixteen 16.16 entries, then the
// fractional half. Each pair of adjacent entries shares a 32-bit word.
struct PackedRow {
    uint32_t integer_xy, integer_zw, fraction_xy, fraction_zw;
};

PackedRow pack(Vec3i xyz, int32_t w) {
    const uint32_t x = uint32_t(xyz.x) << 4, y = uint32_t(xyz.y) << 4;
    const uint32_t z = uint32_t(xyz.z) << 4, t = uint32_t(w) << 4;
    return {(x & 0xffff0000u) | (y >> 16), (z & 0xffff0000u) | (t >> 16),
            (x << 16) | (y & 0xffffu), (z << 16) | (t & 0xffffu)};
}

void write_row(Memory memory, uint32_t output, const PackedRow& row) {
    memory.put32(output, row.integer_xy);
    memory.put32(output + 4, row.integer_zw);
    memory.put32(output + 32, row.fraction_xy);
    memory.put32(output + 36, row.fraction_zw);
}

enum class Packing { basis_only, affine, homogeneous };

void pack_matrix(Memory memory, uint32_t matrix, uint32_t output, Packing mode) {
    // Process columns in order instead of transposing a whole temporary.
    // An overlapping destination can affect the following source column.
    for (unsigned column = 0; column < 3; ++column) {
        const uint32_t src = matrix + 4 * column;
        const Vec3i axis{memory.s32(src), memory.s32(src + 16), memory.s32(src + 32)};
        const auto w = mode == Packing::homogeneous ? memory.s32(matrix + 16 * column + 12) : 0;
        write_row(memory, output + 8 * column, pack(axis, w));
    }
    if (mode != Packing::basis_only) {
        const auto w = mode == Packing::homogeneous ? memory.s32(matrix + 60) : unit;
        write_row(memory, output + 24, pack(integer_vector(memory, matrix + 48), w));
    }
}

struct Trig {
    int32_t sine, cosine;
};

Trig trig(Memory memory, int32_t angle) {
    const auto offset = angle_offset(angle);
    if (!offset) return {0, unit};
    return {memory.s16(trig_table + offset), memory.s16(trig_table + offset + 2)};
}

// Construct Rx * Ry * Rz. The two mixed terms round to nearest before
// the final product, unless the game can skip the Z rotation altogether.
Basis euler_basis(Memory memory, Vec3i angles) {
    const auto [sx, cx] = trig(memory, angles.x);
    const auto [sy, cy] = trig(memory, angles.y);
    const auto [sz, cz] = trig(memory, angles.z);
    const auto mixed = [&](int32_t factor) {
        const int32_t value = factor * sy;
        return angle_offset(angles.z) ? (value + unit / 2) >> 12 : value / unit;
    };
    const int32_t sxsy = mixed(sx), cxsy = mixed(cx);
    return {{cy * cz / unit, -cy * sz / unit, sy},
            {(sxsy * cz + cx * sz) / unit, (cx * cz - sxsy * sz) / unit, -sx * cy / unit},
            {(sx * sz - cxsy * cz) / unit, (cxsy * sz + sx * cz) / unit, cx * cy / unit}};
}

void scale_axis(Memory memory, uint32_t column, int32_t scale) {
    const auto x = memory.s32(column);
    if (scale == unit) return;
    const auto y = memory.s32(column + 16), z = memory.s32(column + 32);
    memory.put32(column, int32_t(product(x, scale)) / unit);
    memory.put32(column + 16, int32_t(product(y, scale)) / unit);
    memory.put32(column + 32, int32_t(product(z, scale)) / unit);
}

void apply_transpose(Memory memory, recomp_context& cpu, uint32_t operation) {
    const auto input = cpu.r5, output = cpu.r6;
    const uint32_t frame = uint32_t(cpu.r29) - 96;
    memory.put32(frame + 80, cpu.r16);
    memory.put32(frame + 84, cpu.r17);
    memory.put32(frame + 88, cpu.r31);
    cpu.r29 = extend(frame);
    cpu.r16 = extend(input);
    cpu.r17 = extend(output);

    const auto temporary = frame + 16;
    cpu.r5 = extend(temporary);
    invoke(revision(0x800589D0, 0x80058A20), memory.ram, &cpu);
    cpu.r4 = extend(temporary);
    cpu.r5 = extend(input);
    cpu.r6 = extend(output);
    invoke(operation, memory.ram, &cpu);

    cpu.r31 = extend(memory.u32(frame + 88));
    cpu.r17 = extend(memory.u32(frame + 84));
    cpu.r16 = extend(memory.u32(frame + 80));
    cpu.r29 = extend(frame + 96);
}

} // namespace

void square_components(uint8_t* ram, recomp_context* ctx) {
    Memory memory{ram, __func__};
    const auto v = integer_vector(memory, ctx->r4);
    store(memory, ctx->r5, Vec3i{int32_t(product(v.x,v.x)), int32_t(product(v.y,v.y)),
                                  int32_t(product(v.z,v.z))});
}

void transform_q12(uint8_t* ram, recomp_context* ctx) {
    Memory memory{ram, __func__};
    const auto v = integer_vector(memory, ctx->r5);
    store(memory, ctx->r6, transform(load_basis(memory, ctx->r4), v, unit));
}

void transform_wide_q12(uint8_t* ram, recomp_context* ctx) {
    Memory memory{ram, __func__};
    const auto v = integer_vector(memory, ctx->r5);
    store(memory, ctx->r6, wide_transform(load_basis(memory, ctx->r4), v, *ctx));
}

void transform_unscaled(uint8_t* ram, recomp_context* ctx) {
    Memory memory{ram, __func__};
    const auto v = integer_vector(memory, ctx->r5);
    store(memory, ctx->r6, transform(load_basis(memory, ctx->r4), v, 1));
}

void transpose_basis(uint8_t* ram, recomp_context* ctx) {
    Memory memory{ram, __func__};
    store_basis(memory, ctx->r5, transpose(load_basis(memory, ctx->r4)));
}

void euler_rotation_q12(uint8_t* ram, recomp_context* ctx) {
    Memory memory{ram, __func__};
    const auto angles = integer_vector(memory, ctx->r4);
    store_basis(memory, ctx->r5, euler_basis(memory, angles));
}

void scaled_rotation_q12(uint8_t* ram, recomp_context* ctx) {
    Memory memory{ram, __func__};
    const uint32_t matrix = ctx->r6;
    const auto angles = integer_vector(memory, ctx->r4);
    store_basis(memory, matrix, euler_basis(memory, angles));
    const auto factors = integer_vector(memory, ctx->r5);
    scale_axis(memory, matrix, factors.x);
    scale_axis(memory, matrix + 4, factors.y);
    scale_axis(memory, matrix + 8, factors.z);
    ctx->r2 = extend(ctx->r5);
}

void multiply_basis_q12(uint8_t* ram, recomp_context* ctx) {
    multiply({ram, __func__}, *ctx, false);
}

void compose_affine_q12(uint8_t* ram, recomp_context* ctx) {
    multiply({ram, __func__}, *ctx, true);
}

void multiply_transposed_basis(uint8_t* ram, recomp_context* ctx) {
    apply_transpose({ram, __func__}, *ctx, revision(0x80058620, 0x80058670));
}

void transform_transposed_unscaled(uint8_t* ram, recomp_context* ctx) {
    apply_transpose({ram, __func__}, *ctx, revision(0x80057A90, 0x80057AE0));
}

void transform_transposed_wide_q12(uint8_t* ram, recomp_context* ctx) {
    apply_transpose({ram, __func__}, *ctx, revision(0x80057930, 0x80057980));
}

void transform_transposed_q12(uint8_t* ram, recomp_context* ctx) {
    apply_transpose({ram, __func__}, *ctx, revision(0x800577F0, 0x80057840));
}

void pack_translation(uint8_t* ram, recomp_context* ctx) {
    Memory memory{ram, __func__};
    write_row(memory, uint32_t(ctx->r5) + 24, pack(integer_vector(memory, ctx->r4), unit));
}

void copy_with_translation(uint8_t* ram, recomp_context* ctx) {
    Memory memory{ram, __func__};
    const uint32_t source = ctx->r5, output = ctx->r6;
    const auto row = pack(integer_vector(memory, ctx->r4), unit);
    write_row(memory, source + 24, row);
    write_row(memory, output + 24, row);
    // The source also receives the new translation. Copy only the basis.
    for (uint32_t start : {0u, 32u}) {
        std::array<uint32_t,6> chunk{};
        for (unsigned i = 0; i < chunk.size(); ++i) chunk[i] = memory.u32(source + start + 4 * i);
        if (!start) {
            ctx->r2 = extend(chunk[0]);
            ctx->r3 = extend(chunk[1]);
        }
        for (unsigned i = 0; i < chunk.size(); ++i) memory.put32(output + start + 4 * i, chunk[i]);
    }
}

void pack_basis(uint8_t* ram, recomp_context* ctx) {
    pack_matrix({ram, __func__}, ctx->r4, ctx->r5, Packing::basis_only);
}

void pack_affine_matrix(uint8_t* ram, recomp_context* ctx) {
    pack_matrix({ram, __func__}, ctx->r4, ctx->r5, Packing::affine);
}

void pack_homogeneous_matrix(uint8_t* ram, recomp_context* ctx) {
    pack_matrix({ram, __func__}, ctx->r4, ctx->r5, Packing::homogeneous);
}

void diagonal_scale_basis(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    // Scaling changes the 3x3 basis only. Keep the translation and bottom row.
    const auto axes = integer_vector(mem, ctx->r4);
    store(mem, ctx->r5,      Vec3i{axes.x, 0, 0});
    store(mem, ctx->r5 + 16, Vec3i{0, axes.y, 0});
    store(mem, ctx->r5 + 32, Vec3i{0, 0, axes.z});
}

} // namespace recovered
