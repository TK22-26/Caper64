#include "chase.h"

namespace recovered {
using namespace chase;
namespace {

constexpr auto target_actor = global(0x800BBAB4);
constexpr auto ground_mesh = global(0x800B2F70);
constexpr auto heading_to_point = revision(0x8005E570, 0x8005E5C0);
constexpr auto chase_speed = 0x1f000u;
constexpr auto catchup_speed = 0x2e000u;

void aim_toward(Scene scene, Actor actor, uint32_t state, uint32_t x, uint32_t z) {
    auto [mem, cpu] = scene;
    const auto from_z = mem.u32(actor.position() + 8);
    scene.call(heading_to_point, 0 - from_z, mem.u32(actor.position()), 0 - z, x);
    const auto facing = mem.u32(actor.base + 40) & 0xfff;
    const auto delta = (0 - uint32_t(cpu.r2) - facing) & 0xfff;
    mem.put32(state + 64, facing << 12);
    mem.put32(state + 68, mem.u32(state + 36));
    // Use the shorter arc. A half turn takes the negative direction.
    const auto duration = mem.u32(state + 36);
    const auto step = delta < 2048 ? (delta << 12) / duration
                                    : 0u - (((4096u - delta) << 12) / duration);
    mem.put32(state + 60, step);
}

void plan_turn(Scene scene, Actor actor, uint32_t state, uint32_t stack) {
    auto [mem, cpu] = scene;
    mem.put32(state + 72, mem.u32(state + 40));
    const Actor target{mem.u32(target_actor)};
    const auto point = stack + 48, adjusted = stack + 64, velocity = stack + 80;
    const auto direction = stack + 96;
    const auto location = integer_vector(mem, target.position());
    cpu.r3 = extend(location.x);
    store(mem, point, location);
    scene.call(0x80042A80, mem.u32(state + 8), actor.position(), point);
    if (cpu.r2) {
        aim_toward(scene, actor, state, mem.u32(point), mem.u32(point + 8));
        return;
    }

    // No detour supplied. A clear route can also reach this path. Sweep a
    // single step on the walk mesh and aim for the clipped endpoint.
    for (unsigned axis : {0u, 4u, 8u}) {
        const auto delta = mem.u32(point + axis) - mem.u32(actor.position() + axis);
        cpu.f0.fl = float(int32_t(delta));
        mem.putf(direction + axis, cpu.f0.fl);
    }
    scene.call(revision(0x80056ACC, 0x80056B1C), direction, direction);
    const float dx = mem.f32(direction) * float(mem.s32(state + 76));
    const float dz = mem.f32(direction + 8);
    mem.put32(velocity + 4, 0);
    mem.put32(velocity, truncate_word(dx));
    cpu.f0.u32l = truncate_word(dz * float(mem.s32(state + 76)));
    const auto mesh = mem.u32(ground_mesh);
    mem.put32(velocity + 8, cpu.f0.u32l);
    mem.put32(stack + 16, velocity);
    mem.put32(stack + 20, adjusted);
    mem.put32(stack + 24, 90);
    mem.put32(stack + 28, 1220);
    scene.call(move_on_mesh, mesh, mem.u32(state + 8), stack + 180, actor.position());
    const auto x = mem.u32(actor.position()) + mem.s32(adjusted) / unit;
    const auto dz_step = mem.s32(adjusted + 8) / unit;
    mem.put32(adjusted, x);
    const auto z = mem.u32(actor.position() + 8) + dz_step;
    mem.put32(adjusted + 8, z);
    aim_toward(scene, actor, state, x, z);
}

void pursue(Scene scene, Actor actor, uint32_t state, uint32_t stack) {
    auto [mem, cpu] = scene;
    const auto groups = global(0x80089E90);
    mem.put32(stack + 16, stack + 176);
    scene.call(revision(0x80069140, 0x80069190), actor.base, groups, mem.u32(groups + 8), 0x80052320);
    scene.call(0x80052708, actor.base, state);
    const Actor target{mem.u32(target_actor)};
    scene.call(distance, target.position(), actor.position());
    mem.put32(state + 76, int32_t(cpu.r2) < 1301 ? chase_speed : catchup_speed);

    const auto delay = mem.u32(state + 72);
    mem.put32(state + 72, delay - 1);
    if (!delay) plan_turn(scene, actor, state, stack);

    const auto turning = mem.u32(state + 68);
    mem.put32(state + 68, turning - 1);
    cpu.r3 = extend(turning);
    if (turning) {
        const auto heading = mem.u32(state + 64);
        cpu.r3 = extend(mem.u32(state + 60));
        const int32_t next = heading + cpu.r3;
        mem.put32(state + 64, next);
        mem.put32(actor.base + 40, next / unit);
    }

    const auto local = stack + 32, rotation = stack + 112;
    scene.yaw(rotation, local, mem.s32(actor.base + 40));
    store(mem, local, Vec3i{0, 0, int32_t(0 - mem.u32(state + 76))});
    scene.call(rotate_wide, rotation, local, actor.velocity());
}

void pursuer_animation(Scene scene, Actor actor, uint32_t state, uint32_t stack) {
    auto [mem, cpu] = scene;
    cpu.r2 = extend(mem.u32(state + 20));
    if (!cpu.r2) return;
    mem.put32(stack + 16, 0x80051514);
    const auto animation = mem.u32(state + 20);
    scene.call(animate, actor.base, state + 88, animation, mem.u32(state + 12));
    mem.put32(actor.base + 68, 0);
    const auto next = mem.u32(state + 12) + 1;
    const auto clip = mem.u32(state + 20);
    mem.put32(state + 12, next);
    cpu.r3 = extend(mem.u32(clip));
    cpu.r2 = next < uint32_t(cpu.r3);
    if (!cpu.r2) {
        cpu.r2 = extend(mem.u32(state + 16));
        mem.put32(state + 12, 0);
        if (cpu.r2) {
            mem.put32(state + 20, 0);
            scene.call(0x800526D8, actor.base, state);
        }
    }
}

void start_pursuit(Scene scene, uint32_t state) {
    auto [mem, cpu] = scene;
    cpu.r2 = extend(mem.u32(state + 56));
    if (cpu.r2) {
        cpu.r3 = extend(int64_t(mem.s32(state + 80)) / int32_t(cpu.r2));
        mem.put32(state + 76, 0);
        mem.put32(state, 1);
        mem.put32(state + 84, cpu.r3);
        cpu.r2 = 1;
    } else {
        cpu.r2 = 2;
        mem.put32(state, 2);
    }
}

} // namespace

void reset_pursuer(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 136, 112, 4};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    const uint32_t state = ctx->r5;
    const bool initial = ctx->r6 != 0;
    const auto clip = mem.u32(state + 24);
    mem.put32(state + 12, 0);
    mem.put32(state + 16, 0);
    mem.put32(state + 40, 6);
    mem.put32(state + 36, 6);
    mem.put32(state + 76, chase_speed);
    mem.put32(state + 80, chase_speed);
    mem.put32(state + 20, clip);

    // Preserve the original scratch vector. The routine rotates the stack
    // contents left by its caller and uses them as an offset to the target.
    const auto local = frame.base + 32, rotation = frame.base + 48;
    scene.yaw(rotation, frame.base + 16, mem.s32(mem.u32(target_actor) + 40));
    scene.call(rotate_vector, rotation, local, local);
    const Actor target{mem.u32(target_actor)};
    uint32_t point[3];
    for (unsigned i = 0; i < 3; ++i) {
        point[i] = mem.u32(local + 4*i) + mem.u32(target.position() + 4*i);
        mem.put32(local + 4*i, point[i]);
    }
    aim_toward(scene, actor, state, point[0], point[2]);
    ctx->r3 = extend(mem.u32(state + 40));
    mem.put32(state + 4, 0);
    mem.put32(state, 2);
    mem.put32(state + 52, 0);
    mem.put32(state + 56, 5);
    mem.put32(state + 72, ctx->r3);
    if (initial) {
        mem.put32(state + 52, 0);
        mem.put32(state + 56, 20);
    }
    ctx->r2 = extend(mem.u32(state + 52));
    if (ctx->r2) mem.put32(state, 0);
    else start_pursuit(scene, state);
}

void resume_pursuer(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 0};
    ctx->r3 = extend(mem.u32(ctx->r5 + 4));
    ctx->r2 = 1;
    if (ctx->r3 == 1) Scene{mem,*ctx}.call(0x800524CC, ctx->r4, ctx->r5, 0);
}

void move_pursuer(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 88, 72, 2};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    const uint32_t state = ctx->r5, delta = frame.base + 32, floor = frame.base + 64;
    const auto mesh = mem.u32(ground_mesh);
    const auto velocity = integer_vector(mem, actor.velocity());
    ctx->r3 = extend(velocity.y);
    store(mem, delta, velocity);
    mem.put32(frame.base + 16, delta);
    mem.put32(frame.base + 20, delta + 16);
    mem.put32(frame.base + 24, 90);
    mem.put32(frame.base + 28, 0);
    scene.call(move_on_mesh, mesh, mem.u32(state + 8), floor, actor.position());
    store(mem, actor.velocity(), integer_vector(mem, delta));
    const auto triangle = mem.u32(floor);
    mem.put32(state + 8, triangle);
    mem.put32(state + 48, mem.u32(triangle + 112));
    for (unsigned axis : {0u, 4u, 8u}) {
        const int32_t step = mem.s32(delta + axis) / unit;
        const auto position = mem.u32(actor.position() + axis);
        if (axis == 8) mem.put32(actor.base + 68, 0);
        ctx->r3 = extend(step);
        ctx->r2 = extend(position + step);
        mem.put32(actor.position() + axis, ctx->r2);
    }
}

void tick_pursuer(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 200, 184, 3};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    const auto state = actor.state();
    ctx->r2 = extend(mem.u32(actor.base + 108));
    if (ctx->r2) return;
    if (const auto cooldown = mem.u32(state + 44)) mem.put32(state + 44, cooldown - 1);
    if (!mem.u32(state + 4)) {
        ctx->r3 = extend(mem.u32(state));
        switch (uint32_t(ctx->r3)) {
        case 0:
            ctx->r3 = extend(mem.u32(state + 52));
            mem.put32(state + 52, ctx->r3 - 1);
            if (!ctx->r3) start_pursuit(scene, state);
            break;
        case 1: {
            const auto remaining = mem.u32(state + 56);
            mem.put32(state + 56, remaining - 1);
            if (remaining) {
                const auto speed = mem.u32(state + 76);
                ctx->r3 = extend(mem.u32(state + 84));
                mem.put32(state + 76, speed + ctx->r3);
            } else {
                ctx->r3 = extend(mem.u32(state + 80));
                mem.put32(state, 2);
                mem.put32(state + 76, ctx->r3);
            }
            [[fallthrough]];
        }
        case 2:
            pursue(scene, actor, state, frame.base);
            break;
        }
    }
    pursuer_animation(scene, actor, state, frame.base);
}

} // namespace recovered
