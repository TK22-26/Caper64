#include "geometry.h"

namespace recovered {
using namespace geometry;
namespace {

constexpr unsigned closed = 1, measured = 2;
constexpr auto sample = revision(0x80066B58,0x80066BA8);
constexpr auto length_lookup = revision(0x80066AB8,0x80066B08);

void named_record(Memory mem, recomp_context& cpu, unsigned table, unsigned stride) {
    SavedFrame frame{mem, cpu, 48, 16, 6};
    const uint32_t count = cpu.r4 + table;
    const auto key = cpu.r5;
    auto record = mem.u32(count + 4);
    for (unsigned index = 0; index < mem.u32(count); ++index, record += stride) {
        cpu.r4 = extend(record);
        cpu.r5 = key;
        invoke(revision(0x8007F920,0x8007F980), mem.ram, &cpu);
        if (!cpu.r2) {
            cpu.r2 = extend(record);
            return;
        }
    }
    cpu.r2 = 0;
}

struct Spline {
    Memory mem;
    uint32_t base;

    uint32_t flags() const { return mem.u32(base); }
    uint32_t count() const { return mem.u32(base + 4); }
    uint32_t lengths() const { return mem.u32(base + 8); }
    uint32_t control(uint32_t index) const { return base + 12 + index * 12; }
};

void request_position(Memory mem, recomp_context& cpu, uint32_t path, uint32_t index,
                      float fraction, uint32_t output) {
    cpu.r4 = extend(path);
    cpu.r5 = extend(index);
    cpu.r6 = extend(std::bit_cast<uint32_t>(fraction));
    cpu.r7 = extend(output);
    invoke(sample, mem.ram, &cpu);
}

void request_length(Memory mem, recomp_context& cpu, uint32_t path, uint32_t index) {
    cpu.r4 = extend(path);
    cpu.r5 = extend(index);
    invoke(length_lookup, mem.ram, &cpu);
}

} // namespace

void find_mesh_record_108(uint8_t* ram, recomp_context* ctx) {
    named_record({ram, __func__}, *ctx, 8, 108);
}

void find_mesh_record_52(uint8_t* ram, recomp_context* ctx) {
    named_record({ram, __func__}, *ctx, 16, 52);
}

void wrapped_control_index(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Spline path{mem, uint32_t(ctx->r4)};
    const auto index = int32_t(ctx->r5 + ctx->r6);
    const int32_t count = path.count();
    // Only the immediately preceding point ever needs negative wrapping.
    if (index < 0) ctx->r5 = extend(count + uint32_t(ctx->r6));
    else if (!count) do_break(revision(0x80066A88,0x80066AD8));
    else ctx->r5 = extend(index % count);
    ctx->r2 = ctx->r5;
}

void spline_length_float(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Spline path{mem, uint32_t(ctx->r4)};
    const uint32_t offset = uint32_t(ctx->r5) * 4;
    ctx->r2 = extend(offset);
    if (path.flags() & measured) {
        ctx->r3 = extend(path.lengths());
        ctx->r2 = extend(ctx->r3 + offset);
        ctx->f0.fl = mem.f32(ctx->r2);
    } else {
        ctx->f0.fl = 0.0f;
    }
}

void spline_length_uint(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const Spline path{mem, uint32_t(ctx->r4)};
    if (!(path.flags() & measured)) {
        ctx->r2 = 0;
        return;
    }
    const float length = mem.f32(path.lengths() + 4 * uint32_t(ctx->r5));
    if (length >= 2147483648.0f) {
        ctx->f0.fl = length - 2147483648.0f;
        ctx->r3 = extend(uint32_t(truncate_word(ctx->f0.fl)) | 0x80000000u);
    } else {
        ctx->f0.u32l = truncate_word(length);
        ctx->r3 = extend(ctx->f0.u32l);
    }
    ctx->r2 = ctx->r3;
}

void sample_cubic_spline(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 48, 16, 5, 40, 1};
    const Spline path{mem, uint32_t(ctx->r4)};
    const uint32_t index = ctx->r5, output = ctx->r7;
    const float t = std::bit_cast<float>(uint32_t(ctx->r6));
    auto control = [&](int offset) {
        ctx->r4 = extend(path.base);
        ctx->r5 = extend(index);
        ctx->r6 = extend(offset);
        invoke(revision(0x80066A60,0x80066AB0), ram, ctx);
        return path.control(ctx->r2);
    };
    const auto a = control(-1), b = path.control(index), c = control(1), d = control(2);
    ctx->r3 = extend(uint32_t(ctx->r2) * 12);

    // Uniform cubic B-spline basis. Keep Horner evaluation and the
    // division by six in single precision to reproduce rounding.
    const float w0 = (((-t + 3)*t - 3)*t + 1) / 6;
    const float w1 = ((t*3 - 6)*t*t + 4) / 6;
    const float w2 = (((t*(-3) + 3)*t + 3)*t + 1) / 6;
    const float w3 = t*t*t / 6;
    for (unsigned axis : {0u,4u,8u}) {
        const float left = w0 * mem.f32(a + axis);
        ctx->f12.fl = w1 * mem.f32(b + axis);
        const float right = w2 * mem.f32(c + axis);
        ctx->f0.fl = mem.f32(d + axis);
        ctx->f14.fl = w3 * ctx->f0.fl;
        mem.putf(output + axis, left + ctx->f12.fl + right + ctx->f14.fl);
    }
}

void sample_cubic_spline_q12(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 32, 1};
    const uint32_t output = ctx->r7, temporary = frame.base + 16;
    const int32_t t = ctx->r6;
    double fraction = t;
    if (t < 0) {
        ctx->f0.d = read_double(mem, revision(0x80093F20,0x80093F80));
        fraction += ctx->f0.d;
    }
    ctx->f0.fl = float(fraction) / unit;
    request_position(mem, *ctx, ctx->r4, ctx->r5, ctx->f0.fl, temporary);
    for (unsigned axis : {0u,4u,8u}) {
        ctx->f0.fl = mem.f32(temporary + axis);
        mem.put32(output + axis, truncate_word(ctx->f0.fl));
    }
}

void measure_spline(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 104, 48, 4, 72, 4};
    const Spline path{mem, uint32_t(ctx->r4)};
    const auto previous = frame.base + 16, current = frame.base + 32;
    const bool loop = path.flags() & closed;
    const auto limit = path.count() - (loop ? 0 : 2);
    for (unsigned index = loop ? 0 : 1; index < limit; ++index) {
        request_position(mem, *ctx, path.base, index, 0, previous);
        float length = 0;
        for (unsigned step = 0; step <= 16; ++step) {
            request_position(mem, *ctx, path.base, index, float(step) / 16.0f, current);
            ctx->r4 = extend(previous);
            ctx->r5 = extend(current);
            invoke(revision(0x80056E00,0x80056E50), ram, ctx);
            length += ctx->f0.fl;
            store(mem, previous, float_vector(mem, current));
        }
        ctx->r3 = extend(path.lengths() + 4 * index);
        mem.putf(ctx->r3, length);
    }
    ctx->r2 = 0;
}

void step_spline_index(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t cursor = ctx->r4, index = ctx->r5;
    const bool loop = mem.u32(mem.u32(cursor)) & closed;
    const bool forward = mem.s32(cursor + 28) > 0;
    const auto next = mem.u32(index) + (forward ? 1u : -1u);
    mem.put32(index, next);
    // Open splines reserve a control point at each end for tangents.
    const int32_t first = loop ? 0 : 1;
    ctx->r2 = 0;
    if (forward) {
        const auto limit = mem.u32(mem.u32(cursor) + 4) - (loop ? 0 : 2);
        ctx->r3 = extend(limit);
        if (int32_t(next) < int32_t(limit)) return;
        mem.put32(index, first);
    } else {
        if (int32_t(next) >= first) return;
        const auto count = mem.u32(mem.u32(cursor) + 4);
        mem.put32(index, count - (loop ? 1 : 3));
    }
    ctx->r2 = 1;
}

void set_spline_speed(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 1, 24, 1};
    const uint32_t cursor = ctx->r4;
    const float speed = std::bit_cast<float>(uint32_t(ctx->r5));
    const auto path = mem.u32(cursor), index = mem.u32(cursor + 24);
    mem.putf(cursor + 4, speed);
    request_length(mem, *ctx, path, index);
    ctx->r2 = extend(mem.u32(cursor + 28));
    ctx->f0.fl = (int32_t(ctx->r2) > 0 ? speed : -speed) / ctx->f0.fl;
    mem.putf(cursor + 12, ctx->f0.fl);
}

namespace {

struct Cursor {
    Memory mem;
    uint32_t base;

    uint32_t path() const { return mem.u32(base); }
    float speed() const { return mem.f32(base + 4); }
    float fraction() const { return mem.f32(base + 8); }
    float delta() const { return mem.f32(base + 12); }
    int32_t yaw_mode() const { return mem.s32(base + 16); }
    int32_t pitch_mode() const { return mem.s32(base + 20); }
    uint32_t index() const { return mem.u32(base + 24); }
    bool forward() const { return mem.s32(base + 28) > 0; }
    bool repeating() const { return mem.u32(base + 32) != 0; }
    uint32_t previous() const { return base + 36; }

    void set_fraction(float t) const { mem.putf(base + 8, t); }
    void set_delta(float dt) const { mem.putf(base + 12, dt); }
};

void store_angle(Memory mem, recomp_context& cpu, uint32_t output, uint32_t mode) {
    const int32_t angle = -int16_t(cpu.r2);
    mem.put32(output, angle);
    if (mem.s32(mode) < 0) mem.put32(output, angle + unit / 2);
}

} // namespace

void spline_position_and_angles(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 136, 112, 5};
    const Cursor state{mem, uint32_t(ctx->r4)};
    const uint32_t position = ctx->r5, angles = ctx->r6;
    const auto ahead = frame.base + 16;
    request_position(mem, *ctx, state.path(), state.index(), state.fraction(), position);
    if (angles) {
        // At low speed, sample slightly ahead to stabilize the facing.
        ctx->f0.d = double(state.speed());
        if (ctx->f0.d < read_double(mem, revision(0x80093F28,0x80093F88))) {
            const bool forward = state.forward();
            ctx->f0.fl = 0.05f;
            const float t = state.fraction() + (forward ? 0.05f : -0.05f);
            request_position(mem, *ctx, state.path(), state.index(), t, ahead);
        } else {
            const auto current = integer_vector(mem, position);
            ctx->r4 = extend(current.z);
            store(mem, ahead, current);
        }
        store(mem, angles, Vec3i{});
        if (state.yaw_mode()) {
            ctx->f0.fl = -mem.f32(ahead + 8);
            ctx->r7 = extend(mem.u32(ahead));
            ctx->f12.fl = -mem.f32(state.previous() + 8);
            ctx->f14.fl = mem.f32(state.previous());
            ctx->r6 = extend(ctx->f0.u32l);
            invoke(revision(0x8005E774,0x8005E7C4), ram, ctx);
            store_angle(mem, *ctx, angles + 4, state.base + 16);
        }
        if (state.pitch_mode()) {
            // Change to the horizontal heading frame, then measure pitch
            // from the resulting local Z and vertical displacement.
            const auto temporary = frame.base + 96, basis = frame.base + 32;
            store(mem, temporary, Vec3i{0,mem.s32(angles + 4),0});
            ctx->r4 = extend(temporary);
            ctx->r5 = extend(basis);
            invoke(revision(0x80058A20,0x80058A70), ram, ctx);
            for (unsigned i : {0u,4u,8u}) {
                const float delta = mem.f32(ahead + i) - mem.f32(state.previous() + i);
                ctx->f0.u32l = truncate_word(delta * unit);
                mem.put32(temporary + i, ctx->f0.u32l);
            }
            ctx->r4 = extend(basis);
            ctx->r5 = ctx->r6 = extend(temporary);
            invoke(revision(0x80057930,0x80057980), ram, ctx);
            ctx->r4 = ctx->r5 = 0;
            ctx->r7 = extend(0u - mem.u32(temporary + 4));
            ctx->r6 = extend(mem.u32(temporary + 8));
            invoke(revision(0x8005E570,0x8005E5C0), ram, ctx);
            store_angle(mem, *ctx, angles, state.base + 20);
        }
    }
    const auto words = integer_vector(mem, position);
    ctx->r2 = extend(words.x);
    ctx->r3 = extend(words.y);
    store(mem, state.previous(), words);
}

void advance_spline_cursor(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 56, 24, 3, 40, 2};
    const Cursor state{mem, uint32_t(ctx->r4)};
    const auto index = frame.base + 16;
    const float progress = state.fraction() + state.delta();
    const bool forward = state.forward();
    state.set_fraction(progress);
    mem.put32(index, state.index());
    uint32_t wrapped = 0;
    for (;;) {
        ctx->f0.fl = state.fraction();
        if (forward ? ctx->f0.fl < 1.0f : ctx->f0.fl > 0.0f) break;
        ctx->r4 = extend(state.base);
        ctx->r5 = extend(index);
        invoke(revision(0x80066ED4,0x80066F24), ram, ctx);
        wrapped |= uint32_t(ctx->r2);
        if (wrapped && !state.repeating()) {
            const Spline path{mem, state.path()};
            const bool loop = path.flags() & closed;
            if (forward) {
                ctx->r3 = extend(path.base);
                mem.put32(index, path.count() - (loop ? 1 : 3));
            } else {
                mem.put32(index, loop ? 0 : 1);
            }
            state.set_fraction(forward ? 1.0f : 0.0f);
            break;
        }
        // Carry excess motion to the next segment in distance units,
        // accounting for its different measured length.
        request_length(mem, *ctx, state.path(), mem.u32(index));
        const float speed = state.speed();
        const float step = (forward ? speed : -speed) / ctx->f0.fl;
        const float remaining = state.fraction() - (forward ? 1.0f : 0.0f);
        const float carried = (step * remaining) / state.delta();
        state.set_delta(step);
        state.set_fraction(forward ? carried : carried + 1.0f);
    }
    mem.put32(state.base + 24, mem.u32(index));
    ctx->r2 = extend(wrapped);
}

void initialize_spline_cursor(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 80, 32, 6, 64, 2};
    const Cursor state{mem, uint32_t(ctx->r4)};
    const uint32_t path = ctx->r5, index = ctx->r6;
    const auto t = std::bit_cast<float>(uint32_t(ctx->r7));
    const auto direction = mem.s32(frame.base + 96);
    const auto repeat = mem.u32(frame.base + 100);
    const auto speed = mem.f32(frame.base + 104);
    const auto pitch = mem.u32(frame.base + 108), yaw = mem.u32(frame.base + 112);
    mem.put32(state.base, path);
    mem.put32(state.base + 24, index);
    mem.put32(state.base + 28, direction);
    mem.put32(state.base + 32, repeat);
    ctx->r2 = extend(repeat);
    mem.putf(state.base + 4, speed);
    request_length(mem, *ctx, path, index);
    state.set_fraction(t);
    ctx->f0.fl = (direction > 0 ? speed : -speed) / ctx->f0.fl;
    state.set_delta(ctx->f0.fl);
    request_position(mem, *ctx, path, index, state.fraction(), state.previous());
    const auto ahead = frame.base + 16;
    const float look_ahead = state.fraction() + (direction > 0 ? 0.05f : -0.05f);
    ctx->f0.fl = 0.05f;
    request_position(mem, *ctx, path, index, look_ahead, ahead);
    // Mirror the sample ahead across the start position to seed a
    // previous position before the first update.
    for (unsigned offset : {0u,4u,8u}) {
        const float next = mem.f32(ahead + offset);
        const float start = mem.f32(state.previous() + offset);
        const float difference = next - start;
        const float previous = start - difference;
        ctx->f0.fl = offset == 8 ? difference : previous;
        mem.putf(state.previous() + offset, previous);
    }
    mem.put32(state.base + 16, yaw);
    mem.put32(state.base + 20, pitch);
}

void free_spline_lengths(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 24, 3};
    const uint32_t collection = ctx->r4;
    Spline path{mem, collection + 8};
    if (mem.u32(collection)) {
        unsigned i = 0;
        do {
            if (path.flags() & measured) {
                ctx->r4 = extend(path.lengths());
                invoke(0x80054D9C, ram, ctx);
            }
            const auto size = 12 + 12 * path.count();
            ctx->r3 = extend(size);
            path.base += size;
        } while (++i < mem.u32(collection));
    }
    ctx->r2 = 0;
}

void initialize_splines(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 16, 4};
    const uint32_t collection = ctx->r4;
    Spline path{mem, collection + 8};
    bool failed = false;
    for (unsigned i = 0; !failed && i < mem.u32(collection); ++i) {
        uint32_t offset = 12;
        for (int32_t j = 0; j < int32_t(path.count()); ++j, offset += 12) {
            const auto point = path.base + offset;
            for (unsigned axis : {0u,4u,8u}) {
                ctx->f0.fl = float(mem.s32(point + axis));
                mem.putf(point + axis, ctx->f0.fl);
            }
        }
        ctx->r4 = offset;
        const auto flags = path.flags();
        if (flags & measured) {
            const auto count = path.count();
            ctx->r4 = extend((count - (flags & closed ? 0 : 2)) * 4);
            ctx->r5 = extend(count);
            invoke(0x80054CAC, ram, ctx);
            mem.put32(path.base + 8, ctx->r2);
            if (ctx->r2) {
                ctx->r4 = extend(path.base);
                invoke(revision(0x80066DBC,0x80066E0C), ram, ctx);
            } else {
                failed = true;
            }
        }
        ctx->r3 = extend(path.count());
        path.base += 12 + 12 * uint32_t(ctx->r3);
    }
    ctx->r2 = !failed;
}

} // namespace recovered
