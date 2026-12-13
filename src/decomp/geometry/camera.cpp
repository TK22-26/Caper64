#include "geometry.h"

namespace recovered {
using namespace geometry;
namespace {

Vec3f cross(Vec3f a, Vec3f b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vec3f scale(Vec3f a, float k) {
    return {a.x * k, a.y * k, a.z * k};
}

enum class Axis { backward, right, up };

float axis_length(Memory mem, recomp_context& cpu, Vec3f axis, Axis which,
                  bool reflection = false, bool custom_up = false) {
    cpu.f12.fl = axis.x * axis.x + axis.y * axis.y + axis.z * axis.z;
    const float value = std::sqrt(cpu.f12.fl);
    if (!std::isnan(value)) return value;

    // The library fallback uses the current stack frame for live temporaries.
    const bool save_pair = reflection && which != Axis::right;
    const bool save_z = !reflection && which == Axis::up;
    const uint32_t spill = cpu.r29 + (custom_up ? 32 : 16);
    if (save_z || save_pair) mem.putf(spill, save_pair ? cpu.f6.fl : axis.z);
    if (save_pair) mem.putf(spill + 4, cpu.f14.fl);
    invoke(revision(0x800761F0, 0x80076240), mem.ram, &cpu);
    if (save_pair) cpu.f14.fl = mem.f32(spill + 4);
    if (save_z || save_pair) cpu.f6.fl = mem.f32(spill);
    return cpu.f0.fl;
}

void camera_pose(Memory mem, recomp_context& cpu, bool custom_up) {
    const uint32_t output = cpu.r4, eye = cpu.r5, target = cpu.r6;
    const uint32_t up_hint = cpu.r7;
    SavedFrame frame{mem, cpu, custom_up ? 128u : 104u, custom_up ? 56u : 32u,
                     custom_up ? 5u : 4u, custom_up ? 80u : 56u, 6};
    auto difference = [&](unsigned offset) {
        return float(int32_t(mem.u32(target + offset) - mem.u32(eye + offset)));
    };
    const float dx = difference(0), dy = difference(4);
    const auto eye_z = mem.u32(eye + 8);
    const Vec3f delta{dx, dy, float(int32_t(mem.u32(target + 8) - eye_z))};
    cpu.r3 = extend(eye_z);
    if (custom_up) cpu.f14.fl = delta.y;
    const auto backward = scale(delta, -1.0f / axis_length(mem, cpu, delta, Axis::backward));
    if (custom_up) cpu.f14.fl = backward.x;
    const auto right_axis = custom_up ? cross(as_float(integer_vector(mem, up_hint)), backward)
                                      : Vec3f{backward.z, 0, -backward.x};
    const auto right = scale(right_axis, 1.0f / axis_length(mem, cpu, right_axis, Axis::right));
    const auto up_axis = cross(backward, right);
    const auto up = scale(up_axis, 1.0f / axis_length(mem, cpu, up_axis, Axis::up, false, custom_up));

    // The game's half-unit bias is applied even for negative components.
    // Keep the exact intermediate spills that remain in the caller's stack.
    const auto bias = [](float component) { return component * unit + 0.5f; };
    auto spill = [&](unsigned offset, float value) { mem.putf(frame.base + offset, value); };
    auto reload = [&](unsigned offset) { return mem.f32(frame.base + offset); };
    float biased_y = bias(backward.y);
    if (custom_up) {
        spill(44, right.z * unit);
        spill(44, bias(right.z));
        spill(20, up.x * unit);
        spill(52, up.y * unit);
        spill(28, bias(up.x));
        spill(52, bias(up.y));
    } else {
        spill(28, backward.y * unit);
        biased_y = reload(28) + 0.5f;
        spill(28, biased_y);
    }
    auto put = [&](unsigned offset, float value) { mem.put32(output + offset, truncate_word(value)); };
    put(0, bias(right.x));
    put(16, custom_up ? bias(right.y) : 0.0f);
    for (uint32_t offset : {12u, 28u, 44u}) mem.put32(output + offset, 0);
    put(32, custom_up ? reload(44) : bias(right.z));
    put(8, bias(backward.x));
    put(24, biased_y);
    put(40, bias(backward.z));
    put(4, custom_up ? reload(28) : bias(up.x));
    put(20, custom_up ? reload(52) : bias(up.y));
    put(36, bias(up.z));
    cpu.f0.u32l = truncate_word(bias(up.z));
    cpu.f12.fl = custom_up ? bias(right.y) : bias(right.z);
    cpu.f14.fl = bias(up.x);
    for (uint32_t offset : {0u, 4u, 8u}) {
        cpu.r2 = extend(mem.u32(eye + offset) << 12);
        mem.put32(output + 48 + offset, cpu.r2);
    }
}

} // namespace

void camera_pose_q12(uint8_t* ram, recomp_context* ctx) {
    camera_pose({ram, __func__}, *ctx, false);
}

void oriented_camera_pose_q12(uint8_t* ram, recomp_context* ctx) {
    camera_pose({ram, __func__}, *ctx, true);
}

void reflection_axes(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 96, 24, 4, 48, 6};
    const uint32_t output = ctx->r4;
    const Vec3f eye{std::bit_cast<float>(uint32_t(ctx->r5)),
                    std::bit_cast<float>(uint32_t(ctx->r6)),
                    std::bit_cast<float>(uint32_t(ctx->r7))};
    const auto target = float_vector(mem, frame.base + 112);
    const auto up_hint = float_vector(mem, frame.base + 124);
    const Vec3f delta{target.x - eye.x, target.y - eye.y, target.z - eye.z};
    constexpr uint32_t minus_one = revision(0x80093DC8, 0x80093E28);
    ctx->f14.fl = up_hint.y;
    ctx->f6.fl = up_hint.z;
    const float depth = axis_length(mem, *ctx, delta, Axis::backward, true);
    const auto backward = scale(delta, float(read_double(mem, minus_one) / depth));
    const auto right_axis = cross(up_hint, backward);
    const float width = axis_length(mem, *ctx, right_axis, Axis::right, true);
    const double one = read_double(mem, minus_one + 8);
    const auto right = scale(right_axis, float(one / width));
    const auto up_axis = cross(backward, right);
    ctx->f14.fl = up_axis.y;
    ctx->f6.fl = up_axis.z;
    ctx->f0.d = one / axis_length(mem, *ctx, up_axis, Axis::up, true);
    const auto up = scale(up_axis, float(ctx->f0.d));
    ctx->f14.fl = up.y;

    // Two 16-byte RSP LookAt records carry signed directions. Positive
    // one is clamped to 127, while negative one is representable as -128.
    auto direction = [&](unsigned offset, float component) {
        const float scaled = component * 128.0f;
        const bool fits = scaled < 127.0f;
        const int32_t value = fits ? truncate_word(scaled) : 127;
        if (fits) ctx->f0.u32l = value;
        else ctx->f0.fl = 127.0f;
        mem.put8(output + offset, uint8_t(value));
    };
    direction(8, right.x);
    direction(9, right.y);
    direction(10, right.z);
    direction(24, up.x);
    direction(25, up.y);
    direction(26, up.z);
    for (unsigned i = 0; i < 8; ++i) mem.put8(output + i, 0);
    for (unsigned i = 0; i < 8; ++i)
        mem.put8(output + 16 + i, i == 1 || i == 5 ? 128 : 0);
    ctx->r2 = 128;
}

} // namespace recovered
