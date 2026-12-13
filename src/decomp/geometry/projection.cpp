#include "geometry.h"

namespace recovered {
using namespace geometry;
namespace {

// Integer projection uses signed word division. Mirror the game's break sites
// for malformed fields of view, invalid clip planes and zero aspect ratios.
int32_t divide(int32_t numerator, int32_t denominator, uint32_t trap) {
    if (denominator == 0) {
        do_break(trap);
        return 0;
    }
    if (numerator == INT32_MIN && denominator == -1) {
        do_break(trap + 24);
        return INT32_MIN;
    }
    return numerator / denominator;
}

void return_normalization(recomp_context& cpu, uint32_t factor) {
    if ((factor & 0xffff) == 0) factor = 1;
    cpu.r3 = extend(factor);
    cpu.r2 = factor & 0xffff;
}

} // namespace

void perspective_q12(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t matrix = ctx->r4;
    const auto half_fov = angle_offset((uint32_t(ctx->r5) & 0xfff) >> 1);
    const int32_t cosine = mem.s16(trig_table + half_fov + 2);
    const int32_t sine = mem.s16(trig_table + half_fov);
    const int32_t aspect = ctx->r6;
    const int32_t focal = divide(cosine * unit, sine, revision(0x80056190, 0x800561E0));
    const uint32_t near_clip = ctx->r7, far_clip = mem.u32(ctx->r29 + 16);
    const int32_t clip_sum = near_clip + far_clip;
    const int32_t depth = near_clip - far_clip;
    const int32_t depth_scale = divide(uint32_t(clip_sum) << 12, depth, revision(0x800561D0, 0x80056220));
    // Split the shift around the division to match the original precision.
    const int32_t depth_bias = divide(near_clip * (far_clip << 5), depth, revision(0x80056214, 0x80056264));
    const int32_t width_scale = divide(uint32_t(focal) << 12, aspect, revision(0x80056248, 0x80056298));

    const int32_t entries[] = {
        width_scale, 0,     0,           0,
        0,           focal, 0,           0,
        0,           0,     depth_scale, -unit,
        0,           0,     int32_t(uint32_t(depth_bias) << 8), 0
    };
    for (int i = 0; i < 16; ++i) mem.put32(matrix + 4 * i, entries[i]);
    return_normalization(*ctx, clip_sum < 3 ? 0xffff : 131072 / clip_sum);
}

void perspective_frustum(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t frame = ctx->r29 - 104;
    const uint32_t matrix = frame + 16, packed = ctx->r4;
    const float left = std::bit_cast<float>(uint32_t(ctx->r5));
    const float right = std::bit_cast<float>(uint32_t(ctx->r6));
    const float bottom = std::bit_cast<float>(uint32_t(ctx->r7));
    const float top = mem.f32(frame + 120), near_clip = mem.f32(frame + 124);
    const float far_clip = mem.f32(frame + 128), scale = mem.f32(frame + 132);
    preserve_double(mem, frame + 88, ctx->f20);
    preserve_double(mem, frame + 96, ctx->f22);
    mem.put32(frame + 80, ctx->r31);
    ctx->r29 = extend(frame);
    ctx->f20.fl = near_clip;
    ctx->f22.fl = far_clip;

    // Identity, frustum coefficients, then a uniform scale. The temporary
    // float matrix is passed to the platform's 16.16 matrix conversion.
    for (int i = 0; i < 16; ++i) mem.putf(matrix + 4 * i, i % 5 == 0 ? 1.0f : 0.0f);
    const float width = right - left, height = top - bottom, depth = far_clip - near_clip;
    const float diameter = near_clip + near_clip;
    ctx->f12.fl = diameter / width;
    ctx->f14.fl = bottom;
    mem.putf(matrix + 60, 0.0f);
    mem.putf(matrix + 44, -1.0f);
    mem.putf(matrix, ctx->f12.fl);
    mem.putf(matrix + 20, diameter / height);
    mem.putf(matrix + 32, (right + left) / width);
    mem.putf(matrix + 36, (top + bottom) / height);
    mem.putf(matrix + 40, -(far_clip + near_clip) / depth);
    mem.putf(matrix + 56, (far_clip * -2.0f * near_clip) / depth);
    for (int i = 0; i < 16; ++i) {
        const auto at = matrix + 4 * i;
        ctx->f0.fl = mem.f32(at) * scale;
        mem.putf(at, ctx->f0.fl);
    }
    ctx->r2 = 0;
    ctx->r3 = extend(matrix + 64);
    ctx->r4 = extend(matrix);
    ctx->r5 = extend(packed);
    ctx->r6 = extend(matrix + 64);
    ctx->r7 = extend(matrix + 60);
    invoke(revision(0x80078B40, 0x80078BA0), ram, ctx);

    constexpr uint32_t constants = revision(0x80093DB0, 0x80093E10);
    const double clip_sum = double(near_clip + far_clip);
    ctx->f0.d = read_double(mem, constants);
    uint32_t normalization = 0xffff;
    if (clip_sum > ctx->f0.d) {
        const double value = read_double(mem, constants + 8) / clip_sum;
        ctx->f0.d = read_double(mem, constants + 16);
        if (value >= ctx->f0.d) {
            ctx->f0.d = value - ctx->f0.d;
            normalization = uint32_t(int32_t(ctx->f0.d)) | 0x80000000u;
        } else {
            normalization = uint32_t(int32_t(value));
            ctx->f0.u32l = normalization;
        }
    }
    return_normalization(*ctx, normalization);
    ctx->r31 = extend(mem.u32(frame + 80));
    ctx->f22.d = read_double(mem, frame + 96);
    ctx->f20.d = read_double(mem, frame + 88);
    ctx->r29 = extend(frame + 104);
}

namespace {

void refresh_perspective(Memory mem, recomp_context* ctx, uint32_t output,
                         uint32_t half_fov, uint32_t first_trap) {
    const int32_t cosine = mem.s16(trig_table + half_fov + 2);
    const int32_t sine = mem.s16(trig_table + half_fov);
    const auto vertical = divide(cosine * unit, sine, first_trap);
    const auto horizontal = divide(uint32_t(vertical) << 12, mem.s32(output + 84),
                                   first_trap + 0x34);
    auto focal_pixels = [&](unsigned dimension, unsigned focal, int32_t factor, uint32_t trap) {
        const int32_t half_size = mem.s32(output + dimension) >> 1;
        const uint32_t span = mem.u32(output + dimension);
        mem.put32(output + focal, int32_t(product(factor, half_size)) >> 12);
        return divide(span << 11, mem.s32(output + focal), trap);
    };
    const auto inv_y = focal_pixels(72,104,vertical,first_trap + 0x84);
    const auto inv_x = focal_pixels(68,100,horizontal,first_trap + 0xd4);
    ctx->r3 = extend(mem.u32(output + 96));
    mem.put32(output + 112, inv_y);
    mem.put32(output + 108, inv_x);
    mem.put32(ctx->r29 + 16, ctx->r3);
    ctx->r4 = extend(output);
    ctx->r5 = extend(mem.u32(output + 88));
    ctx->r6 = extend(mem.u32(output + 84));
    ctx->r7 = extend(mem.u32(output + 92));
    invoke(revision(0x80056160,0x800561B0), mem.ram, ctx);
    ctx->r2 &= 0xffff;
    mem.put32(output + 64, ctx->r2);
}

} // namespace

void change_clip_planes(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 32, 1};
    const auto output = uint32_t(ctx->r7);
    mem.put32(output + 88, ctx->r4);
    const auto half_fov = angle_offset((mem.u32(output + 88) & 0xfff) >> 1);
    mem.put32(output + 92, ctx->r5);
    mem.put32(output + 96, ctx->r6);
    refresh_perspective(mem, ctx, output, half_fov, revision(0x80062F6C,0x80062FBC));
}

void resize_viewport(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 32, 1};
    const auto output = mem.u32(frame.base + 56);
    const auto half_fov = angle_offset((mem.u32(output + 88) & 0xfff) >> 1);
    mem.put32(output + 68, ctx->r4);
    mem.put32(output + 72, ctx->r5);
    mem.put32(output + 76, ctx->r6);
    mem.put32(output + 80, ctx->r7);
    refresh_perspective(mem, ctx, output, half_fov, revision(0x800630F0,0x80063140));
}

void initialize_perspective(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 32, 1};
    const auto output = mem.u32(frame.base + 72);
    mem.put32(output + 88, ctx->r4);
    const auto viewport = frame.base + 56;
    const auto width = mem.u32(viewport), height = mem.u32(viewport + 4);
    const auto left = mem.u32(viewport + 8), top = mem.u32(viewport + 12);
    const auto half_fov = angle_offset((mem.u32(output + 88) & 0xfff) >> 1);
    mem.put32(output + 84, ctx->r5);
    mem.put32(output + 92, ctx->r6);
    mem.put32(output + 96, ctx->r7);
    mem.put32(output + 68, width);
    mem.put32(output + 72, height);
    mem.put32(output + 76, left);
    mem.put32(output + 80, top);
    refresh_perspective(mem, ctx, output, half_fov, revision(0x80063294,0x800632E4));
}

} // namespace recovered
