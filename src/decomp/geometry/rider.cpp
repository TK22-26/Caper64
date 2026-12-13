#include "chase.h"

namespace recovered {
using namespace chase;
namespace {

constexpr uint32_t path = global(0x80095598);
constexpr auto mesh = global(0x800B2F70);
constexpr auto wall_test = revision(0x80064E78, 0x80064EC8);
constexpr auto transpose = revision(0x800589D0, 0x80058A20);
constexpr auto length = revision(0x80056CF4, 0x80056D44);

// A turn can lead or trail the path's tangent, up to 0x480 units either way.
void steer(Memory mem, uint32_t heading, uint32_t state, int32_t delta) {
    const auto turned = mem.u32(heading) + delta;
    mem.put32(heading, turned);
    const int32_t upper = mem.u32(state + 40) + 0x480;
    if (int32_t(turned) > upper) mem.put32(heading, upper);
    const int32_t lower = mem.u32(state + 40) - 0x480;
    if (mem.s32(heading) < lower) mem.put32(heading, lower);
}

void steer_rider(Memory mem, Actor actor, uint32_t state) {
    const uint32_t heading = actor.base + 40;
    const uint16_t buttons = mem.u16(controls);
    if (buttons & 0x300) {
        // Left and right can both be held. The second input wins the lean pose.
        if (buttons & 0x100) {
            steer(mem, heading, state, 40);
            mem.put32(mem.u32(state + 84) + 116, -60);
            if (mem.u32(state + 68)) mem.put32(state + 32, 0);
        }
        if (mem.u16(controls) & 0x200) {
            steer(mem, heading, state, -40);
            mem.put32(mem.u32(state + 84) + 116, 60);
            if (const auto poses = mem.u32(state + 68)) mem.put32(state + 32, mem.u32(poses) - 1);
        }
        return;
    }

    const int stick = mem.s8(controls + 2);
    if (std::abs(stick) > 8) steer(mem, heading, state, (stick * 1780) / unit);
    if (const auto poses = mem.u32(state + 68)) {
        const auto per_tick = (mem.u32(poses) << 8) / 160;
        const int32_t offset = per_tick * mem.s8(controls + 2);
        mem.put32(state + 32, offset);
        const int32_t frame = offset / 256 + (mem.u32(mem.u32(state + 68)) >> 1);
        mem.put32(state + 32, frame);
        if (frame < 0) mem.put32(state + 32, 0);
        const auto animation = mem.u32(state + 68);
        const auto selected = mem.u32(state + 32);
        const auto count = mem.u32(animation);
        if (selected >= count) mem.put32(state + 32, count - 1);
    }
    const int lean = -mem.s8(controls + 2);
    mem.put32(mem.u32(state + 84) + 116, lean);
}

void align_path(Scene scene, Actor actor, uint32_t state, uint32_t stack) {
    auto [mem, cpu] = scene;
    const auto angles = stack + 48, delta = stack + 64, point = stack + 80;
    const auto rotation = stack + 96;
    scene.call(sample_path, path, point, angles);
    scene.yaw(rotation, delta, mem.s32(angles + 4));
    scene.call(transpose, rotation, rotation);
    const int32_t x = truncate_word(mem.f32(point));
    const int32_t z = truncate_word(mem.f32(point + 8));
    cpu.r3 = extend(x);
    cpu.f0.u32l = z;
    store(mem, delta, Vec3i{x, 0, z});
    mem.put32(delta, mem.u32(actor.position()) - x);
    const auto dz = mem.u32(actor.position() + 8) - z;
    mem.put32(delta + 4, 0);
    mem.put32(delta + 8, dz);
    scene.call(rotate_wide, rotation, delta, delta, z);

    const int32_t error = mem.s32(delta + 8);
    if (error == INT32_MIN || std::abs(error) < 30)
        mem.put32(state + 40, (mem.u32(angles + 4) & 0xfff) + unit);
    const int32_t correction = 0u - 2 * mem.u32(delta + 8);
    cpu.f0.fl = float(truncate_word(float(correction))) + mem.f32(path + 4);
    const float speed = cpu.f0.fl > 0 ? cpu.f0.fl : 0;
    scene.call(set_speed, path, std::bit_cast<uint32_t>(speed));
    scene.call(advance_path, path);
}

void move_rider(Scene scene, Actor actor, uint32_t state, uint32_t stack) {
    auto [mem, cpu] = scene;
    const auto groups = global(0x80089E80);
    const auto contacts = stack + 160, floor = stack + 164, delta = stack + 32;
    mem.put32(contacts, 0);
    mem.put32(stack + 16, contacts);
    scene.call(revision(0x80069140, 0x80069190), actor.base, groups, mem.u32(groups + 12), 0x80051860);

    const auto motion = integer_vector(mem, actor.velocity());
    cpu.r3 = extend(motion.y);
    store(mem, delta, motion);
    mem.put32(stack + 16, delta);
    mem.put32(stack + 20, actor.velocity());
    mem.put32(stack + 24, 70);
    mem.put32(stack + 28, unit);
    const auto current = mem.u32(state + 52);
    scene.call(move_on_mesh, mem.u32(mesh), current, floor, actor.position());
    const auto next = mem.u32(floor);
    mem.put32(state + 52, next);
    const auto triangle = mem.u32(state + 52);
    mem.put32(state + 16, mem.u32(next + 112));
    scene.call(wall_test, triangle, actor.position());
    mem.put32(actor.position() + 4, cpu.r2);
    for (unsigned axis : {0u, 8u}) {
        const int32_t step = mem.s32(delta + axis) / unit;
        mem.put32(actor.position() + axis, mem.u32(actor.position() + axis) + step);
    }
    mem.put32(state + 36, mem.u32(actor.base + 40));
}

void rider_pose(Scene scene, Actor actor, uint32_t state, uint32_t stack) {
    auto [mem, cpu] = scene;
    if (mem.u32(state + 60)) {
        mem.put32(stack + 16, 0x800514D8);
        const auto animation = mem.u32(state + 60);
        scene.call(animate, actor.base, state + 88, animation, mem.u32(state + 20));
        mem.put32(actor.base + 68, 0);
        const uint32_t next = mem.u32(state + 20) + 1;
        const auto clip = mem.u32(state + 60);
        mem.put32(state + 20, next);
        const auto count = mem.u32(clip);
        cpu.r3 = extend(count);
        if (next >= count) {
            const auto repeat = mem.u32(state + 56);
            mem.put32(state + 20, 0);
            if (repeat) scene.call(0x80052108, actor.base, state);
        }
    }
    if (!mem.u32(state)) {
        cpu.r5 = extend(mem.u32(state + 68));
        if (cpu.r5)
            scene.call(revision(0x8005F590, 0x8005F5E0), state + 88, cpu.r5, mem.u32(state + 32));
    }
}

} // namespace

void accelerate_rider(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 136, 112, 5};
    Scene scene{mem, *ctx};
    const uint32_t actor = ctx->r4, state = ctx->r5;
    ctx->r2 = extend(mem.u32(state + 28));
    if (ctx->r2) return;

    // Combine the course tangent and the rider's heading, both at equal thrust.
    const auto angles = frame.base + 16, impulse = frame.base + 32, rotation = frame.base + 48;
    for (auto source : {state, actor}) {
        scene.yaw(rotation, angles, mem.s32(source + 40));
        store(mem, impulse, Vec3i{0, 0, -0x2200});
        scene.call(rotate_vector, rotation, impulse, source == state ? state + 4 : impulse);
    }
    for (unsigned axis : {0u, 8u}) {
        const auto current = mem.u32(state + 4 + axis);
        ctx->r3 = extend(mem.u32(impulse + axis));
        if (axis) mem.put32(state + 8, 0);
        ctx->r2 = extend(current + ctx->r3);
        mem.put32(state + 4 + axis, ctx->r2);
    }
}

void damp_rider_speed(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t actor = ctx->r4, state = ctx->r5;
    ctx->r2 = extend(mem.u32(state + 28));
    if (ctx->r2) return;
    const bool slow = mem.s32(state + 48) < 10;
    const int32_t x = mem.s32(actor + 24), z = mem.s32(actor + 32);
    const int32_t brake_x = slow ? (x >> 2) : x / 10;
    const int32_t brake_z = slow ? (z >> 2) : z / 10;
    mem.put32(actor + 24, x - brake_x);
    mem.put32(actor + 32, z - brake_z);
    ctx->r3 = extend(slow ? brake_x : z >> 31);
    ctx->r2 = extend(brake_z);
}

void integrate_rider_velocity(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 224, 192, 6};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    const uint32_t state = ctx->r5;
    ctx->r2 = extend(mem.u32(state + 28));
    if (ctx->r2) return;
    const uint32_t planar = frame.base + 16, angles = frame.base + 32, rotated = frame.base + 48;
    const uint32_t rotation = frame.base + 64, inverse = frame.base + 128;

    const auto heading = mem.u32(actor.base + 40);
    ctx->r3 = extend(mem.u32(state + 36));
    scene.yaw(rotation, angles, heading - ctx->r3);
    scene.call(rotate_wide, rotation, actor.velocity(), rotated);
    const uint32_t lateral = mem.u32(rotated);
    ctx->r3 = extend(mem.u32(actor.base + 40));
    mem.put32(actor.velocity(), lateral);
    mem.put32(actor.velocity() + 8, mem.u32(rotated + 8));

    // Convert velocity to the local frame, remove 1/8 of sideways drift and
    // rotate back before applying the latest acceleration.
    scene.yaw(rotation, angles, ctx->r3);
    scene.call(transpose, rotation, inverse);
    scene.call(rotate_wide, inverse, actor.velocity(), rotated);
    const int32_t side = mem.s32(rotated);
    ctx->r3 = extend(side >> 3);
    mem.put32(rotated, side - (side >> 3));
    scene.call(rotate_wide, rotation, rotated, actor.velocity());
    if (mem.u16(controls) & 0x8000) {
        const int32_t x = mem.s32(state + 4), z = mem.s32(state + 12);
        mem.put32(state + 4, x - (x >> 1));
        mem.put32(state + 12, z - (z >> 1));
    }
    for (unsigned axis : {0u, 4u, 8u}) {
        const auto component = mem.u32(actor.velocity() + axis);
        const auto impulse = mem.u32(state + 4 + axis);
        if (axis == 8) ctx->r3 = extend(mem.s32(actor.velocity()) >> 12);
        mem.put32(actor.velocity() + axis, component + impulse);
    }
    store(mem, planar, Vec3i{int32_t(ctx->r3), 0, mem.s32(actor.velocity() + 8) >> 12});
    scene.call(length, planar);
    mem.put32(state + 48, ctx->r2);
    scene.call(0x80051A80, actor.base, state);
}

void update_rider_motion(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 192, 168, 5};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    const uint32_t state = ctx->r5;
    move_rider(scene, actor, state, frame.base);
    steer_rider(mem, actor, state);
    align_path(scene, actor, state, frame.base);
}

void finish_rider_reaction(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    const uint32_t state = ctx->r5;
    ctx->r3 = extend(mem.u32(state));
    ctx->r2 = 1;
    if (ctx->r3 == 1) {
        ctx->r2 = extend(mem.u32(state + 64));
        mem.put32(state + 56, 0);
        mem.put32(state + 20, 0);
        mem.put32(state, 0);
        mem.put32(state + 60, ctx->r2);
    }
}

void tick_rider(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 40, 24, 2};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    const auto state = actor.state();
    ctx->r2 = extend(mem.u32(actor.base + 108));
    if (ctx->r2) return;
    scene.call(0x80051698, actor.base, state);
    if (auto emitter = mem.u32(actor.base + 244)) {
        ctx->r3 = extend(mem.u32(course));
        if (uint32_t(ctx->r3) == global(0x80089C30)) {
            const int32_t mid = mem.s32(mem.u32(state + 68)) / 2;
            ctx->r3 = extend(mid);
            uint32_t tilt = mem.u32(state + 32) - mid;
            if (int32_t(tilt) < 0) tilt = 0 - tilt;
            ctx->f0.fl = float(int32_t(tilt));
            scene.call(0x80039BBC, emitter, ctx->f0.u32l);
        }
        scene.call(0x80039C48, actor.base, mem.u32(actor.base + 244));
    }
    for (const auto timer : {state + 24, state + 28})
        if (const auto left = mem.u32(timer)) mem.put32(timer, left - 1);
    ctx->r3 = extend(mem.u32(state));
    switch (uint32_t(ctx->r3)) {
    case 0:
    case 1:
        scene.call(0x80051CB0, actor.base, state);
        scene.call(0x80051994, actor.base, state);
        scene.call(0x80051B14, actor.base, state);
        mem.put32(actor.base + 68, 0);
        break;
    case 3:
        if (!mem.u32(fade_frames)) {
            mem.put32(global(0x800BB014), 0);
            scene.call(revision(0x8005B420, 0x8005B470));
            scene.call(remove_object, actor.base);
            if (auto other = mem.u32(pursuer)) scene.call(remove_object, other);
        }
        break;
    }
    rider_pose(scene, actor, state, frame.base);
    scene.call(0x80039F78, actor.position());
}

} // namespace recovered
