#include "chase.h"

namespace recovered {
using namespace chase;

void begin_chase_fade(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    Scene{mem,*ctx}.fade(ctx->r5, 3);
}

void play_rider_cue(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 0};
    Scene{mem, *ctx}.cue(180);
}

void play_pursuer_cue(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 0};
    Scene{mem, *ctx}.cue(212);
}

void aim_chase_camera(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 48, 32, 1, 40, 1};
    Scene scene{mem, *ctx};
    const auto sample = frame.base + 16;
    scene.call(sample_path, camera_path, sample, 0);
    const auto eye = float_vector(mem, sample);
    const Actor subject{mem.u32(rider)};
    store(mem, camera_eye, Vec3i{truncate_word(eye.x), truncate_word(eye.y), truncate_word(eye.z)});
    ctx->f0.u32l = truncate_word(eye.z);
    scene.call(distance, subject.position(), camera_eye);

    const float separation = float(int32_t(ctx->r2));
    const Actor current{mem.u32(rider)};
    mem.put32(camera_eye + 4, mem.u32(camera_eye + 4) + 500);
    const Vec3i target = integer_vector(mem, current.position());
    ctx->r2 = extend(target.x);
    ctx->r3 = extend(current.base);
    store(mem, camera_target, target);
    scene.call(revision(0x80055DDC, 0x80055E2C), camera_pose, camera_eye, camera_target, camera_up);
    const auto planes = integer_vector(mem, clip_planes);
    scene.call(revision(0x80062F1C, 0x80062F6C), planes.x, planes.y, planes.z, game_view);

    // The farther the rider is from the camera, the slower the path scrolls.
    const double limit = read_double(mem, global(0x80093D30));
    ctx->f0.d = separation;
    float speed = 0;
    if (!(limit < separation)) {
        ctx->f0.d = (limit - separation) / read_double(mem, global(0x80093D38));
        speed = float(ctx->f0.d);
    }
    scene.call(set_speed, camera_path, std::bit_cast<uint32_t>(speed));
}

void advance_chase_camera(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 2};
    Scene scene{mem, *ctx};
    const uint32_t actor = ctx->r4, state = ctx->r5;
    scene.call(advance_path, camera_path);
    if (!ctx->r2) {
        scene.call(0x80051550, actor, state);
        return;
    }
    const uint32_t follower = mem.u32(pursuer);
    if (follower) mem.put32(follower + 168, 2);
    ctx->r3 = extend(mem.u32(state));
    if (ctx->r3 != 3) scene.call(0x80051460, actor, state);
    ctx->r2 = 1;
    mem.put32(course_finished, 1);
}

void stagger_rider(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 2};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    const auto state = actor.state();
    const bool obstacle = ctx->r5 != 0;
    ctx->r3 = ctx->r2 = 0;
    if (mem.u32(state + 24)) return;

    mem.put32(state + 24, 90);
    mem.put32(state + 56, 1);
    mem.put32(state + 20, 0);
    const auto animation = mem.u32(state + (obstacle ? 76 : 72));
    const auto settings = mem.u32(course);
    if (!obstacle) {
        ctx->r3 = 6;
        mem.put32(state + 28, 6);
        store(mem, actor.velocity(), Vec3i{});
    } else {
        ctx->r3 = extend(settings);
    }
    store(mem, state + 4, Vec3i{});
    mem.put32(state + 60, animation);
    scene.call(sound, actor.base, mem.u32(settings + (obstacle ? 4 : 8)), 0, unit);
    if (obstacle) mem.put32(state + 28, 6);
    else scene.call(sound, actor.base, 0x80, 0, unit);

    const bool unlimited = mem.u32(global(0x800B2FE8)) != 0;
    mem.put32(state, 1);
    if (!unlimited) {
        scene.call(adjust_counter, -1);
        constexpr auto remaining = global(0x800BAFF4);
        if (ctx->r2 && mem.s32(remaining) <= 0) {
            ctx->r3 = extend(mem.u32(state));
            mem.put32(remaining, 0);
            mem.put32(course_finished, 0);
            if (ctx->r3 != 3) scene.call(0x80051460, actor.base, state);
        }
    }
    ctx->r2 = ctx->r3 = 1;
}

void rider_contact(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 88, 72, 2};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    const uint32_t other = ctx->r5, points = frame.base + 24;
    const uint32_t type = mem.u32(other + 4);
    ctx->r3 = extend(type);
    ctx->r2 = 0;
    switch (type) {
    case 2:
        if (!scene.touches(other, actor.base, points)) {
            ctx->r2 = 0;
            return;
        }
        if (!mem.u32(actor.state() + 24) && scene.deflect(actor, points, frame.base + 56))
            scene.call(0x8005171C, actor.base, 1);
        ctx->r2 = 1;
        return;
    case 5:
        if (!scene.touches(other, actor.base, points)) {
            ctx->r2 = 0;
            return;
        }
        scene.call(adjust_counter, 1);
        if (ctx->r2) {
            scene.call(sound, actor.base, 0x88, 0, unit);
            scene.call(remove_object, other);
        }
        ctx->r2 = 1;
        return;
    case 16:
        if (auto handler = mem.u32(other + 144)) scene.call(handler, other, actor.base);
        return;
    default:
        return;
    }
}

void pursuer_contact(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 88, 72, 3};
    Scene scene{mem, *ctx};
    const Actor actor{uint32_t(ctx->r4)};
    const uint32_t other = ctx->r5, points = frame.base + 40;
    const uint32_t type = mem.u32(other + 4);
    ctx->r3 = extend(type);
    ctx->r2 = 0;
    if (type != 2 && type != 17) return;
    if (!scene.touches(other, actor.base, points)) {
        ctx->r2 = 0;
        return;
    }
    const auto state = actor.state();
    if (type == 17) {
        if (mem.u32(state + 4) == 1) {
            ctx->r2 = 1;
            return;
        }
        scene.call(0x8005171C, other, 0);
        if (ctx->r2) {
            const auto animation = mem.u32(state + 28);
            mem.put32(state + 4, 1);
            mem.put32(state + 12, 0);
            mem.put32(state + 16, 1);
            mem.put32(state + 20, animation);
            ctx->r2 = 1;
            return;
        }
    } else if (mem.u32(state + 44) || !scene.deflect(actor, points, frame.base + 24)) {
        ctx->r2 = 0;
        return;
    }
    const int32_t full = mem.s32(state + 80);
    mem.put32(state + 56, 5);
    const int32_t reduced = full / mem.s32(state + 56);
    mem.put32(state, 1);
    mem.put32(state + 76, 0);
    mem.put32(state + 44, 30);
    mem.put32(state + 84, reduced);
    ctx->r3 = extend(type == 2 ? 30 : reduced);
    ctx->r2 = 1;
}

} // namespace recovered
