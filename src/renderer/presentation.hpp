#pragma once
#include "hle/rt64_application.h"
#include "scooby/preferences.hpp"
#include "scooby/view.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <mutex>

namespace caper {
// The VI worker reads this switch when drawing into the swap chain.
void use_fsr1(bool enabled);

// Game frames alternate retraces. The room loop runs at 30 Hz, but the
// Controller Pak prompts, menus and still images do not all use that clock.
// Use the world-view multiply from scene_display and the HUD fog command
// from drawHudActors to recognize those frames in either USA revision.
struct SceneSequence {
    struct Camera {
        std::array<float,9> axes{};
        std::array<uint32_t,3> shot{};
        bool world=false, hud=false;
        bool complete() const { return world && hud; }
    };
    Camera current{}, previous{};
    void begin(const uint8_t* ram,bool usa11) {
        current={};
        if(!ram) return;
        // The view matrix omits translation (objects are eye-relative).
        // A cut to a parallel camera can have an identical rotation. Compare
        // the level, room and active camera from player/scene.hpp and player.hpp.
        const auto word=[&](uint32_t offset) {
            uint32_t value;
            std::memcpy(&value,ram+offset+(usa11?0x60:0),sizeof(value));
            return value;
        };
        current.shot={word(0xBB970),word(0xBB060),word(0xC0268)};
    }
    void matrix(const RT64::RSP& rsp) {
        if(current.world || current.hud || rsp.projectionMatrixStackSize<1) return;
        const auto& matrix=rsp.viewMatrixStack[rsp.projectionMatrixStackSize-1];
        for(int i=0;i<3;++i) for(int j=0;j<3;++j)
            current.axes[3*i+j]=float(matrix[i][j]);
        current.world=true;
    }
    void finish(RT64::State& state) {
        // Avoid interpolating a camera cut as a fast sweep. Relative camera
        // rotation has squared matrix distance 4*(1-cos(angle)). A quarter
        // is about 20 degrees in one game frame.
        float distance=0;
        for(size_t i=0;i<current.axes.size();++i) {
            const float delta=current.axes[i]-previous.axes[i];
            distance+=delta*delta;
        }
        const bool continuous=current.complete() && previous.complete() &&
            current.shot==previous.shot && distance<0.25f;
        state.setRefreshRate(continuous?30:0);
        previous=current;
    }
};

struct Presentation {
    using Config=RT64::UserConfiguration;
    double width=1.0;
    SceneSequence scenes;
    bool world_view=false, previous_interpolation=false;

    // The presentation ID is signalled after the first image in a batch.
    // Later images can still be sampling the old render targets. Finish
    // both workers before a view change lets RT64 destroy those targets.
    static void replace_targets(RT64::Application& app) {
        app.workloadQueue->waitForWorkloadId(app.state->workloadId);
        app.presentQueue->waitForPresentId(app.state->presentId);
        app.workloadQueue->waitForIdle();
        app.presentQueue->waitForIdle();
        {
            auto& resources=*app.sharedQueueResources;
            const std::scoped_lock lock(resources.interpolatedMutex);
            for(auto& batch:resources.interpolatedFrames) {
                batch={};
                batch.count=1;
            }
        }
        app.updateUserConfig(true);
    }

    bool update_view(RT64::Application& app,const scooby::launcher::Preferences& p) {
        auto& user=app.userConfig;
        const bool automatic=p.game.resolution==1;
        const bool upscale=p.game.upscaler==1 && automatic;
        uint32_t w=p.width,h=p.height;
        if((p.game.aspect==5 || upscale) && app.sharedQueueResources) {
            auto& queue=*app.sharedQueueResources;
            const std::scoped_lock lock(queue.configurationMutex);
            if(queue.swapChainHeight && queue.swapChainWidth) {
                w=queue.swapChainWidth;
                h=queue.swapChainHeight;
            }
        }
        width=scooby::view::width_factor(p.game.aspect,w,h);
        auto mode=Config::AspectRatio::Original;
        double target=scooby::view::reference;
        const double visible_width=world_view?width:1.0;
        if(visible_width>1.0) {
            // The RSP projection scales against the VI's physical pixel
            // count, not the TV shape. The VI then fits the widened view to
            // the output. Leave 2D origins centered in the original safe area.
            double source=scooby::view::reference;
            if(app.state && app.state->viHistory.top().vi.visible()) {
                const auto size=app.state->viHistory.top().vi.fbSize();
                if(size[0] && size[1]) source=double(size[0])/double(size[1]);
            }
            mode=Config::AspectRatio::Manual;
            target=source*visible_width;
        }
        const auto resolution=p.game.resolution==0?Config::Resolution::Original:
            (automatic && !upscale)?Config::Resolution::WindowIntegerScale:Config::Resolution::Manual;
        double multiplier=double(std::max(p.game.resolution,1));
        if(upscale) {
            // The 480x240 input is displayed at 320x240 proportions. Aim
            // for half the fitted output height in whole source multiples
            // so both axes can benefit. Never lower an explicit user scale.
            const double fitted=std::min(double(h),double(w)/(scooby::view::reference*visible_width));
            multiplier=std::clamp(std::round(fitted/480.0),1.0,double(Config::ResolutionMultiplierLimit));
        }
        if(user.aspectRatio==mode && user.aspectTarget==target &&
           user.resolution==resolution && user.resolutionMultiplier==multiplier) return false;
        user.resolution=resolution;
        user.resolutionMultiplier=multiplier;
        user.aspectRatio=mode;
        user.aspectTarget=target;
        return true;
    }

    void configure(RT64::Application& app,const scooby::launcher::Preferences& p,bool initial,bool frame_generation=false) {
        const auto& next=p.game;
        auto& user=app.userConfig;
        const auto filter=next.filtering==0?Config::Filtering::AntiAliasedPixelScaling:
            next.filtering==1?Config::Filtering::Linear:Config::Filtering::Nearest;
        const bool native_interpolation=scooby::frontend::interpolate(next);
        const auto rate=!native_interpolation?Config::RefreshRate::Original:
            next.refresh==1?Config::RefreshRate::Display:Config::RefreshRate::Manual;
        const int target=native_interpolation && next.refresh>1?next.refresh:60;
        const bool resized=update_view(app,p);
        using Mode=RT64::EnhancementConfiguration::Presentation::Mode;
        const auto mode=(native_interpolation || frame_generation)?Mode::SkipBuffering:Mode::Console;
        const bool retimed=user.refreshRate!=rate || user.refreshRateTarget!=target ||
                           app.enhancementConfig.presentation.mode!=mode;
        const bool changed=resized || retimed || user.filtering!=filter;
        use_fsr1(next.upscaler==1);
        user.filtering=filter;
        user.refreshRate=rate;
        user.refreshRateTarget=target;
        // Skip buffering lets the presenter match the just-drawn color
        // buffer to VI history. Real console retraces still drive game time.
        app.enhancementConfig.presentation.mode=mode;
        // Fill rectangles use inclusive lower-right coordinates. Without
        // RT64's one-pixel scissor snap a 0..479 clear misses the last
        // quarter pixel and fails the full-width test on expanded frames.
        const bool snap=next.aspect!=0;
        const bool snap_changed=app.enhancementConfig.rect.fixRectLR!=snap;
        app.enhancementConfig.rect.fixRectLR=snap;
        if(retimed || resized || snap_changed) scenes={};
        if(!initial) {
            if(retimed || snap_changed) app.updateEnhancementConfig();
            if(changed) replace_targets(app);
        }
    }

    void begin(RT64::Application& app,const scooby::launcher::Preferences& p,const uint8_t* ram,bool usa11) {
        // Each previous task has completed before we begin another one.
        // No present event can consume frames if its VI never arrived. Free
        // those targets before a resize waits for the old presentation.
        if(previous_interpolation && app.state->workloadId) {
            const auto& last=app.workloadQueue->workloads[app.workloadQueue->previousWriteCursor()];
            if(last.presentId==app.state->presentId && last.viOriginalRate)
                app.presentQueue->skipInterpolation();
        }
        previous_interpolation=scooby::frontend::interpolate(p.game);
        if((p.game.aspect || (p.game.upscaler && p.game.resolution==1)) && update_view(app,p)) {
            replace_targets(app);
            scenes={};
        }
        scenes.begin(p.game.refresh ? ram : nullptr,usa11);
    }

    void finish(RT64::Application& app,const scooby::launcher::Preferences& p) {
        // The full sync submits this list to RT64. Change the projection
        // before submission so a static title, Pak dialog, or pause screen
        // stays in its original 4:3 frame, including the first transition.
        if(p.game.aspect && world_view!=scenes.current.complete()) {
            world_view=scenes.current.complete();
            if(update_view(app,p)) replace_targets(app);
            scenes.previous={};
        }
        if(scooby::frontend::interpolate(p.game)) scenes.finish(*app.state);
    }

    void pause(RT64::Application& app) {
        // Both queues are drained. Repeating the whole batch of in-between
        // frames here would replay the last movement behind each menu redraw.
        auto& resources=*app.sharedQueueResources;
        const std::scoped_lock lock(resources.interpolatedMutex);
        auto& batch=resources.interpolatedFrames[resources.interpolatedFramesIndex];
        if(batch.count>1) {
            batch={};
            batch.count=1;
        }
        scenes={};
    }
};
} // namespace caper
