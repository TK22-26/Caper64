#include "chase.h"

namespace recovered {
using namespace chase;
namespace {

constexpr auto active_player = global(0x800BBA80);
constexpr auto camera = global(0x80094DE0);
constexpr auto countdown = global(0x800BAF78);
constexpr auto time_left = global(0x800BBA10);
constexpr auto still_playing = revision(0x8006A1A8, 0x8006A1F8);
constexpr auto round_duration = 450;

struct CatchRound : Scene {
    Actor actor;
    uint32_t state, stack;

    void setup_camera() const {
        const auto preset = mem.u32(state);
        call(0x80039F78, preset + 16);
        const auto eye = mem.u32(state);
        call(revision(0x80055DDC, 0x80055E2C), camera, eye + 16, eye + 28, eye + 40);
        const auto clipping = integer_vector(mem, mem.u32(state) + 52);
        call(revision(0x80062F1C, 0x80062F6C), clipping.x, clipping.y, clipping.z, game_view);
        call(0x80039F9C, camera);

        // This scene reads the live camera record for each color component.
        const auto channel = [&](unsigned at) { return mem.u8(mem.u32(state) + at); };
        mem.put8(global(0x800B328C), channel(72));
        mem.put8(global(0x800C02C0), channel(73));
        cpu.r6 = channel(74);
        cpu.r5 = extend(mem.u32(mem.u32(state) + 64));
        const auto end = mem.u32(mem.u32(state) + 68);
        mem.put8(global(0x800B329C), cpu.r6);
        mem.put32(global(0x800BB000), cpu.r5);
        mem.put32(global(0x800B2FD0), end);
        mem.put8(global(0x800C15D0), channel(76));
        mem.put8(global(0x800BAFEC), channel(77));
        mem.put8(global(0x800BB0B1), channel(78));
        constexpr auto lights = global(0x800849D0);
        const auto color = [&](unsigned slot, unsigned source) {
            for (unsigned i = 0; i < 3; ++i) mem.put8(lights + slot + i, channel(source + i));
            mem.put8(lights + slot + 3, 0);
        };
        color(0,80);
        color(4,80);
        for (unsigned i = 0; i < 3; ++i) {
            color(8 + i*16, 84 + i*4);
            color(12 + i*16, 84 + i*4);
            color(16 + i*16, 96 + i*4);
        }
        mem.put32(global(0x800C02C8), camera);
    }

    void open() const {
        cpu.r2 = extend(mem.u32(fade_frames));
        if (cpu.r2) return;
        mem.put32(mem.u32(active_player) + 64, 1);
        setup_camera();
        call(0x80053A80, state + 4);
        const auto owner = mem.u32(global(0x800B3288));
        mem.put32(state + 92, cpu.r2);
        mem.put32(actor.base + 64, 0);
        mem.put32(owner + 64, 1);
        for (auto item = mem.u32(global(0x800BBAA0)); item; item = mem.u32(item + 104)) {
            const auto active = mem.u32(item + 264);
            if (active) {
                mem.put32(item + 64, 1);
                mem.put32(item + 264, 0);
            }
        }
        constexpr int frames = 12;
        constexpr int black = 255 << 16;
        mem.put32(fade_frames, frames);
        mem.put32(global(0x800B2FC4), black);
        for (auto channel : {0x800BAFE0u, 0x800C0BA2u, 0x800BB16Cu, 0x800BFB68u})
            mem.put8(global(channel), 0);
        mem.put32(state + 184, 1);
        mem.put32(global(0x800BB098), -black / frames);
        cpu.r2 = 1;
        cpu.r3 = extend(-black / frames);
    }

    void announce() const {
        cpu.r2 = extend(mem.u32(fade_frames));
        if (cpu.r2) return;
        mem.put32(global(0x800BB014), 1);
        mem.put32(countdown, 20);
        mem.put32(time_left, round_duration);
        call(sound, 0, 0x87, 0, unit);
        mem.put32(state + 184, 2);
        cpu.r2 = 2;
    }

    void start() const {
        cpu.r2 = extend(mem.u32(countdown) - 1);
        mem.put32(countdown, cpu.r2);
        if (cpu.r2) return;
        call(revision(0x80069B90,0x80069BE0), mem.u32(global(0x800C15AC)));
        const auto thrower = mem.u32(state + 92);
        mem.put32(global(0x800C06C0), cpu.r2);
        mem.put32(time_left, round_duration);
        mem.put32(state + 184, 3);
        call(0x80053608, thrower);
        cpu.r2 = 1;
        mem.put32(countdown, 1);
    }

    void accelerate(bool left) const {
        const auto acceleration = state + 144, velocity = state + 148;
        int32_t current = mem.s32(acceleration);
        if ((left && current > 0) || (!left && current < 0)) {
            mem.put32(velocity, 0);
            mem.put32(acceleration, 0);
            current = mem.s32(acceleration);
        }
        const int32_t next = uint32_t(current) + (left ? -2 * unit : 2 * unit);
        mem.put32(acceleration, next);
        if (next < -4 * unit && left) mem.put32(acceleration, -4 * unit);
        if (next > 4 * unit && !left) mem.put32(acceleration, 4 * unit);
        const auto previous = mem.u32(velocity);
        const int32_t speed = previous + mem.u32(acceleration);
        mem.put32(velocity, speed);
        if (speed > 20 * unit) mem.put32(velocity, 20 * unit);
        if (mem.s32(velocity) < -20 * unit) mem.put32(velocity, -20 * unit);
    }

    void move(bool digital) const {
        const auto point = stack + 24, angles = stack + 40, matrix = stack + 56;
        yaw(matrix, angles, mem.s32(actor.base + 40));
        const auto stride = digital ? mem.s32(state + 148) : mem.s8(controls + 2) / 4;
        store(mem, point, Vec3i{stride, 0, 0});
        call(rotate_vector, matrix, point, point);
        for (unsigned axis : {0u, 4u, 8u}) {
            const auto component = mem.s32(point + axis);
            const auto step = digital ? component / unit : component;
            cpu.r3 = extend(step);
            mem.put32(point + axis, mem.u32(actor.position() + axis) + step);
            if (digital && axis == 8) cpu.r6 = extend(uint32_t(component) + (component < 0 ? 0xfff : 0));
        }
        call(distance, state + 108, point);
        cpu.r3 = extend(mem.u32(state + 196));
        if (uint32_t(cpu.r2) < uint32_t(cpu.r3)) {
            mem.put32(actor.position(), mem.u32(point));
            mem.put32(actor.position() + 4, mem.u32(point + 4));
            mem.put32(actor.position() + 8, mem.u32(point + 8));
        } else {
            const bool right = digital ? (mem.u16(controls) & 0x100) != 0 : mem.s8(controls + 2) >= 0;
            const auto endpoint = integer_vector(mem, state + (right ? 132 : 120));
            cpu.r3 = extend(endpoint.y);
            store(mem, actor.position(), endpoint);
        }
        mem.put32(actor.base + 68, 0);
    }

    void pose(unsigned slot, unsigned cursor) const {
        mem.put32(stack + 16, 0);
        const auto clip = mem.u32(state + slot);
        call(animate, actor.base, state + 236, clip, mem.u32(state + cursor));
        mem.put32(actor.base + 68, 0);
    }

    void reaction(unsigned active, unsigned slot, unsigned cursor) const {
        cpu.r4 = extend(actor.base);
        if (!mem.u32(state + active)) return;
        pose(slot, cursor);
        const auto next = mem.u32(state + cursor) + 1;
        const auto clip = mem.u32(state + slot);
        mem.put32(state + cursor, next);
        cpu.r3 = extend(mem.u32(clip));
        if (next >= uint32_t(cpu.r3)) {
            mem.put32(state + cursor, 0);
            mem.put32(state + active, 0);
        }
    }

    void conclude() const {
        cpu.r2 = extend(mem.u32(global(0x800BBA98)));
        if (cpu.r2) return;
        if (mem.u32(state + 192) >= 12 && mem.u32(state + 188) >= 12) call(0x8003BA00);
        const auto left = mem.u32(state + 192);
        mem.put32(state + 176, 0);
        mem.put32(state + 180, 0);
        const auto right = mem.u32(state + 188);
        if (left || right) {
            cpu.r2 = left ? (right ? 7 : 5) : 6;
            mem.put32(state + 184, cpu.r2);
            mem.put32(state + (left ? 168 : 172), 0);
        } else {
            mem.put32(state + 184, 8);
            call(sound, actor.base, 0x7c, 0, unit);
            mem.put32(state + 176, cpu.r2);
        }
    }

    void play() const {
        cpu.r3 = extend(mem.u32(time_left));
        if (cpu.r3 == 430) mem.put32(countdown, 0);
        constexpr auto groups = global(0x800849A4);
        const auto count = mem.u32(groups + 4);
        mem.put32(stack + 16, stack + 120);
        call(revision(0x80069140,0x80069190), actor.base, groups, count, 0x8004C04C);
        if (std::abs(int(mem.s8(controls + 2))) > 8) move(false);
        cpu.r3 = mem.u16(controls);
        if (cpu.r3 & 0x300) {
            accelerate((cpu.r3 & 0x200) != 0);
            move(true);
        }
        reaction(100, 208, 172);
        reaction(104, 212, 168);
        reaction(96, 204, 164);
        cpu.r3 = extend(mem.u32(state + 160));
        if (int32_t(cpu.r3) >= round_duration) {
            conclude();
            return;
        }
        mem.put32(state + 160, cpu.r3 + 1);
        cpu.r2 = extend(mem.u32(time_left) - 1);
        cpu.r3 = mem.s32(state + 160) < round_duration;
        mem.put32(time_left, cpu.r2);
        if (!cpu.r3) call(0x80053600, mem.u32(state + 92));
    }

    void cue(unsigned offset, unsigned id) const {
        call(still_playing, mem.u32(state + offset));
        if (!cpu.r2) {
            call(sound, actor.base, id, 0, unit);
            mem.put32(state + offset, cpu.r2);
        }
    }

    void consume_piece(unsigned top, unsigned elapsed) const {
        // Every two frames the next visible piece is removed from the stack.
        const unsigned piece = elapsed / 2;
        if (piece >= 12) return;
        const auto slot = state + 236 + 4 * (top - piece);
        if (mem.u32(mem.u32(slot) + 132) & 0x10) {
            call(adjust_counter, 1);
            if (cpu.r2) cue(176, 0x3A);
            cue(180, 0x38);
        }
        call(revision(0x8005B394,0x8005B3E4), mem.u32(slot), 0);
    }

    void score(unsigned phase) const {
        const unsigned slot = phase == 5 ? 224 : phase == 6 ? 220 : 216;
        const unsigned cursor = phase == 6 ? 172 : 168;
        pose(slot, cursor);
        const auto frame = mem.u32(state + cursor);
        mem.put32(state + cursor, frame + 1);
        if (phase == 6) consume_piece(16, frame - 23);
        else if (phase == 7 && frame >= 113) consume_piece(16, frame - 113);
        else consume_piece(39, frame - 53);
        const auto clip = mem.u32(state + slot);
        const auto next = mem.u32(state + cursor);
        cpu.r2 = extend(mem.u32(clip));
        cpu.r3 = next < uint32_t(cpu.r2);
        if (!cpu.r3) call(0x8004BCC8, actor.base, state);
    }
};

} // namespace

void tick_catch_round(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 152, 128, 4};
    const Actor actor{uint32_t(ctx->r4)};
    CatchRound round{{mem, *ctx}, actor, actor.state(), frame.base};
    ctx->r2 = extend(mem.u32(actor.base + 108));
    if (ctx->r2) return;
    const auto phase = mem.u32(actor.base + 348);
    ctx->r3 = extend(phase);
    ctx->r2 = extend(phase * 4);
    switch (phase) {
    case 0: round.open(); break;
    case 1: round.announce(); break;
    case 2: round.start(); break;
    case 3: round.play(); break;
    case 4: ctx->r2 = extend(global(0x80093640) + phase * 4); break;
    case 5: case 6: case 7: round.score(phase); break;
    case 8:
        round.call(still_playing, mem.u32(actor.state() + 176));
        if (!ctx->r2) round.call(0x8004BCC8, actor.base, actor.state());
        break;
    case 9:
        ctx->r2 = extend(mem.u32(fade_frames));
        if (!ctx->r2) round.call(0x8004BD40, actor.base, actor.state());
        break;
    }
}

} // namespace recovered
