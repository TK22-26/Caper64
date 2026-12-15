// Native presentation and input for Caper64.
#define SCOOBY_RENDERER_EXPORT
#include "renderer_bridge.h"
#include "hle/rt64_application.h"
#include "game_overlay.hpp"
#include "display_trial.hpp"
#include "pad_feedback.hpp"
#include "presentation.hpp"
#include "dlssg/session.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <future>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
namespace {
std::string last_error;
void ensure(bool ok,const char* reason) { if(!ok) throw std::runtime_error(reason); }
void interrupt_callback() {} // Synchronous task result returns MI bits to caller.
uint64_t ticks() {
    using namespace std::chrono;
    return uint64_t(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
using caper::Controls;
using caper::Preferences;

// Frame generation chooses the Vulkan loader before the window opens. Read
// the selected profile once so both use the same settings from the start.
Preferences startup_preferences(scooby::frontend::Channel& channel) {
    channel.open_environment();
    return channel.preferences();
}

// Block just the keys, buttons and axes held at a menu transition. A held
// confirmation button must not also press A in the game after resuming.
struct ReleaseGate {
    std::array<bool,256> keys{};
    uint32_t buttons=0;
    bool stick=false, click=false;
    void hold(const Controls& state) {
        keys=state.keys;
        buttons=state.buttons();
        stick=std::hypot(state.pad.sThumbLX,state.pad.sThumbLY)>5000;
        click=state.click;
    }
    Controls filter(Controls state) {
        for(size_t i=0;i<keys.size();++i) {
            keys[i]&=state.keys[i];
            if(keys[i]) state.keys[i]=false;
        }
        buttons&=state.buttons();
        auto& pad=state.pad;
        pad.wButtons&=uint16_t(~buttons);
        if(buttons&(1u<<16)) pad.bLeftTrigger=0;
        if(buttons&(1u<<17)) pad.bRightTrigger=0;
        if(buttons&(3u<<18)) pad.sThumbRY=0;
        if(buttons&(3u<<20)) pad.sThumbRX=0;
        stick&=std::hypot(pad.sThumbLX,pad.sThumbLY)>5000;
        if(stick) pad.sThumbLX=pad.sThumbLY=0;
        click&=state.click;
        if(click) state.click=false;
        return state;
    }
};

struct Context {
    scooby::frontend::Channel launcher;
    Preferences prefs=startup_preferences(launcher);
    caper::FrameSession generation;
    caper::Window window{prefs};
    caper::Presentation presentation;
    caper::Overlay overlay;
    ReleaseGate gate;
    caper::PadFeedback feedback;
    caper::DisplayTrial display_trial;
    bool ready=false, menu=false, open_pending=false, toggle_down=false, mute_down=false, fullscreen_down=false;
    bool opened_by_pad=false;
    uint64_t last_input_poll=0, last_redraw=0, save_at=0;
    ScoobyInputSample cached_input{};
    uint8_t* ram=nullptr;
    std::array<uint8_t,64> header{};
    std::array<uint8_t,4096> dmem{},imem{};
    std::array<uint32_t,8> dpc{};
    std::array<uint32_t,14> vi{},last_vi{};
    uint32_t scene_buffer=0;
    uint32_t mi=0;
    std::unique_ptr<RT64::Application> app;
    explicit Context(bool fallback=false): generation(prefs.game,fallback) {}
    ~Context() {
        save();
        if(app) app->end();
    }
    void save() {
        if(!save_at) return;
        try {
            if(display_trial.active()) {
                // Never persist an unconfirmed mode, including during exit.
                auto safe=prefs;
                display_trial.revert(safe);
                launcher.configure(safe);
            } else launcher.configure(prefs);
            scooby::frontend::write(launcher->applied_serial,scooby::frontend::read(launcher->settings_serial));
            overlay.save_failed=false;
            save_at=0;
        } catch(const std::exception& e) {
            // A brief file lock should not lose the user's latest edits.
            // Retry on resume, on exit or after the backoff if still open.
            if(!overlay.save_failed.exchange(true))
                std::fprintf(stderr,"Could not save game preferences: %s\n",e.what());
            save_at=ticks()+1500;
        }
    }
    void configure(const Preferences& p,bool initial=false,bool resized=false) {
        const bool resize=!resized && !p.fullscreen && (p.width!=prefs.width || p.height!=prefs.height);
        const bool switch_mode=p.window_mode()!=prefs.window_mode() || (p.window_mode()==2 &&
            (p.display_width!=prefs.display_width || p.display_height!=prefs.display_height));
        if(!initial) {
            if(resize || resized || switch_mode || p.game.resolution!=prefs.game.resolution ||
               p.game.aspect!=prefs.game.aspect || p.game.upscaler!=prefs.game.upscaler)
                generation.pause();
            if(p.game.refresh!=prefs.game.refresh) generation.change(p.game);
        }
        const int actual=!initial && (resize || switch_mode) ? window.apply(p,resize) : p.window_mode();
        presentation.configure(*app,p,initial,generation.enabled());
        if(!initial) {
            const int prior_width=prefs.display_width,prior_height=prefs.display_height;
            prefs=p;
            if(switch_mode) {
                window.sync_mode(prefs,actual);
                if(window.retained_display.exchange(false)) {
                    prefs.display_width=prior_width;
                    prefs.display_height=prior_height;
                    prefs.display_fallback=true;
                }
            }
            save_at=ticks()+250;
        }
    }

    void drain() {
        app->workloadQueue->waitForWorkloadId(app->state->workloadId);
        app->presentQueue->waitForPresentId(app->state->presentId);
        app->workloadQueue->waitForIdle();
        app->presentQueue->waitForIdle();
    }
    void present() {
        const auto previous=app->state->presentId;
        if(scene_buffer && scooby::frontend::interpolate(prefs.game)) {
            // The VI interrupt runs before the game swaps buffers. Two
            // retraces may both name the old image, then a later pair can
            // name both images. Present each finished scene on its first
            // retrace. Only adjust our copy of the progressive VI registers.
            const auto screen=app->core.decodeVI();
            const auto game_buffer=[](uint32_t address) {
                // The two 480 x 240 color buffers in geometry/graphics.cpp.
                return address==0x38F800u || address==0x3C7C00u;
            };
            if(screen.visible() && !screen.status.serrate && screen.status.type==VI_STATUS_TYPE_16_BIT &&
               screen.width==480 && game_buffer(screen.fbAddress()) && game_buffer(scene_buffer)) {
                vi[1]=scene_buffer+screen.width*2;
                // A changed scanline alone would queue a second wait behind
                // the whole batch and stall audio. RT64 still checks RAM.
                vi[4]=0;
            }
        }
        last_vi=vi;
        app->updateScreen();
        if(ready || app->state->presentId==previous || !app->state->lastScreenVI.visible()) return;
        // The present ID alone is signalled before the swapchain submission.
        // Wait for the presentation worker to finish its first drawn frame.
        drain();
        if(!overlay.drawn.load(std::memory_order_acquire)) return;
        ready=true;
        scooby::frontend::write(launcher->first_frame,1);
#ifndef _WIN32
        if(auto* data=std::getenv("CAPER64_DATA"); data && *data) {
            const auto dir=std::filesystem::path(data)/"operations";
            std::error_code ec;
            std::filesystem::create_directories(dir,ec);
            if(!ec) std::ofstream(dir/"game-ready")<<"1\n";
        }
#endif
    }
    void redraw() {
        // RT64 filters duplicate VIs. Repeat the last presentation if needed,
        // after both workers have finished using it. Never rerun game tasks.
        drain();
        generation.pause();
        presentation.pause(*app);
        const auto previous=app->state->presentId;
        const auto original=vi;
        vi=last_vi;
        app->updateScreen();
        vi=original;
        if(app->state->presentId==previous) {
            auto& queue=*app->presentQueue;
            auto& last=queue.presents[queue.previousWriteCursor()];
            app->state->advancePresent(last,true);
            queue.repeatLastPresent();
        }
    }
    void poll(uint64_t now) {
        using Action=caper::menu::Action;
        last_input_poll=now;
        Controls input=window.poll(prefs.game.device);
#ifdef _WIN32
        // Alt+Tab normally restores the chosen mode on return. Notify the
        // menu only if the window thread could no longer re-enter it.
        if(window.display_lost.exchange(false) && prefs.window_mode()==2) {
            window.sync_mode(prefs,1);
            if(menu)overlay.sync(prefs);
        }
#endif
        const bool focus=window.focused();
        if(!focus) {
            // Keyboard and pointer input belong to the foreground app. The
            // selected pad can still drive the game and its controller menu.
            Controls background;
            background.connected=input.connected;
            background.family=input.family;
            if(input.connected && !prefs.pause_inactive) background.pad=input.pad;
            input=background;
        }
        const bool can_control=focus || (input.connected && !prefs.pause_inactive);
        const auto& keys=input.keys;
        const bool chord=(input.pad.wButtons&0x30)==0x30;
        const bool toggle=keys[27] || keys[121] || chord;
        const bool mode=keys[122] || (keys[18] && keys[13]);
        const bool mute=keys[17] && keys['M'];
        bool change_mode=mode && !fullscreen_down;
        bool change_mute=mute && !mute_down;
        const bool change_menu=toggle && !toggle_down;
        fullscreen_down=mode;
        mute_down=mute;
        toggle_down=toggle;

        Preferences next=prefs;
        bool changed=false;
        bool closing=false, keep=false, revert=false;
        if(menu) {
            bool modal=false;
            const auto action=overlay.consume(next,change_menu && !display_trial.active(),changed,modal);
            keep=action==Action::keep_display;
            revert=action==Action::revert_display;
            if(modal) change_mode=change_mute=false;
            if(action==Action::reconnect) {
                gate.hold(input);
                window.reconnect_controller();
            }
            closing=action==Action::resume || action==Action::quit;
            if(action==Action::quit) window.close_requested=true;
        } else if(change_menu && !display_trial.active()) {
            open_pending=!open_pending;
            // Keep the prompt device even after the release gate consumes the chord.
            opened_by_pad=chord;
        }
        bool ended_trial=false;
        if(display_trial.active()) {
            change_mode=change_mute=false;
            const bool timed_out=!display_trial.seconds(now);
            if(keep || revert || timed_out || prefs.display_fallback) {
                if(prefs.display_fallback) display_trial.deadline=0;
                else display_trial.finish(next,keep && !timed_out);
                ended_trial=changed=true;
                closing=display_trial.opened_menu && menu;
                overlay.end_display_prompt(closing);
                gate.hold(input);
            }
        }
        // A slot change takes effect on the next poll. Keep edits to the
        // previous family with that device until the new sample arrives.
        // The device may change on the same poll that closes the menu.
        // Never deliver the old slot's sample to gameplay or vibration.
        if(next.game.device!=prefs.game.device)input.connected=false;
        scooby::frontend::write(launcher->gamepad_connected,input.connected);
        const auto family=input.connected ? input.family : scooby::frontend::PadFamily::none;
        const auto before=next.game.profiles.active;
        if(scooby::frontend::select_profile(next.game,family)) {
            feedback.reset(window);
            if(menu)overlay.sync_controller(family);
            if(before!=next.game.profiles.active)changed=true;
            else prefs.game.profiles.connected=family;
        }
        const auto size=window.resized.exchange(0);
        const bool resized=size && !prefs.fullscreen &&
            (int(size>>16)!=prefs.width || int(size&0xffff)!=prefs.height);
        if(resized) {
            next.width=int(size>>16);
            next.height=int(size&0xffff);
            changed=true;
        }
        if(change_mode) { next.fullscreen=!next.fullscreen; changed=true; }
        if(change_mute) { next.game.muted=!next.game.muted; changed=true; }
        if(changed) {
            const auto previous=prefs;
            configure(next,false,resized);
            if(!ended_trial && (prefs.window_mode()!=previous.window_mode() ||
               caper::DisplayTrial::size(prefs)!=caper::DisplayTrial::size(previous)))
                display_trial.start(prefs,previous,now,menu);
            if(menu && (ended_trial || resized || change_mode || change_mute || prefs.display_fallback))
                overlay.sync(prefs);
        }
        if(closing) {
            gate.hold(input);
            menu=false;
            save();
        } else if(!menu && (open_pending || display_trial.active()) && ready && can_control) {
            gate.hold(input);
            open_pending=false;
            generation.pause();
            menu=true;
            overlay.open(prefs,opened_by_pad,scooby::frontend::display_sizes(window.handle));
            last_redraw=0;
        }
        if(save_at && (now>=save_at || window.close_requested)) save();
        auto filtered=gate.filter(input);
        if(mode) filtered.keys[13]=false;
        if(mute) filtered.keys['M']=false;
        cached_input={};
        if(menu) {
            overlay.input(filtered,display_trial.seconds(now));
        } else if(can_control && !open_pending) {
            const auto mapped=scooby::frontend::map_input(prefs.game,filtered.keys,
                filtered.connected ? &filtered.pad : nullptr);
            cached_input.buttons=mapped.buttons;
            cached_input.stick_x=mapped.x;
            cached_input.stick_y=mapped.y;
        }
        if(ready && !window.close_requested && (closing || (menu && now-last_redraw>=16))) {
            last_redraw=now;
            redraw();
        }
        cached_input.pause_requested=menu || (ready && prefs.pause_inactive && !focus);
        if(cached_input.pause_requested || window.close_requested) generation.pause();
        const bool vibrate=ready && input.connected && !cached_input.pause_requested &&
            !open_pending && !window.close_requested;
        feedback.sample(window,ram,header[0x3f^3]==1,prefs.game.device,vibrate ? prefs.game.rumble : 0);
        cached_input.settings_valid=1;
        cached_input.volume=prefs.game.volume;
        cached_input.muted=prefs.game.muted;
        cached_input.language=prefs.game.language;
        cached_input.backups=prefs.game.backups;
        cached_input.wide_scale_q16=scooby::view::fixed_width(presentation.width);
    }
};
uint32_t beword(const uint8_t* bytes) {
    return uint32_t(bytes[0])<<24|uint32_t(bytes[1])<<16|uint32_t(bytes[2])<<8|bytes[3];
}
}
namespace {
void* create_renderer(uint8_t* ram,uint32_t bytes,const uint8_t* header,uint32_t api,uint32_t languages,
                      bool fallback,bool& attempted) {
    ensure(ram && header && bytes==8*1024*1024 && !(api&~0x101u),"renderer ABI arguments invalid");
    ensure((api&1)!=0,"Caper64 requires Vulkan");
    auto context=std::make_unique<Context>(fallback);
    attempted=context->generation.attempted_start();
    context->ram=ram;
    caper::menu::available_languages=languages|1u;
    const auto requested_language=context->prefs.game.language;
    context->prefs.game.language=scooby::frontend::installed_language(requested_language,languages);
    for(unsigned i=0;i<64;++i) context->header[i^3]=header[i];
    RT64::Application::Core core{};
    core.window=context->window.handle; core.HEADER=context->header.data(); core.RDRAM=ram;
    core.DMEM=context->dmem.data(); core.IMEM=context->imem.data(); core.MI_INTR_REG=&context->mi;
    core.DPC_START_REG=&context->dpc[0]; core.DPC_END_REG=&context->dpc[1];
    core.DPC_CURRENT_REG=&context->dpc[2]; core.DPC_STATUS_REG=&context->dpc[3];
    core.DPC_CLOCK_REG=&context->dpc[4]; core.DPC_BUFBUSY_REG=&context->dpc[5];
    core.DPC_PIPEBUSY_REG=&context->dpc[6]; core.DPC_TMEM_REG=&context->dpc[7];
    core.VI_STATUS_REG=&context->vi[0]; core.VI_ORIGIN_REG=&context->vi[1]; core.VI_WIDTH_REG=&context->vi[2];
    core.VI_INTR_REG=&context->vi[3]; core.VI_V_CURRENT_LINE_REG=&context->vi[4]; core.VI_TIMING_REG=&context->vi[5];
    core.VI_V_SYNC_REG=&context->vi[6]; core.VI_H_SYNC_REG=&context->vi[7]; core.VI_LEAP_REG=&context->vi[8];
    core.VI_H_START_REG=&context->vi[9]; core.VI_V_START_REG=&context->vi[10]; core.VI_V_BURST_REG=&context->vi[11];
    core.VI_X_SCALE_REG=&context->vi[12]; core.VI_Y_SCALE_REG=&context->vi[13]; core.checkInterrupts=interrupt_callback;
    RT64::ApplicationConfiguration config; config.appId="Caper64";
    config.detectDataPath=false; config.useConfigurationFile=false;
    context->app=std::make_unique<RT64::Application>(core,config);
    auto& app=*context->app;
    const auto selected=RT64::UserConfiguration::GraphicsAPI::Vulkan;
    app.userConfig.graphicsAPI=selected; app.userConfig.developerMode=false; app.userConfig.idleWorkActive=false;
    app.userConfig.resolution=RT64::UserConfiguration::Resolution::Original;
    app.userConfig.aspectRatio=RT64::UserConfiguration::AspectRatio::Original;
    app.userConfig.extAspectRatio=RT64::UserConfiguration::AspectRatio::Original;
    app.userConfig.refreshRate=RT64::UserConfiguration::RefreshRate::Original;
    app.userConfig.antialiasing=RT64::UserConfiguration::Antialiasing::None;
    app.emulatorConfig.framebuffer.renderToRAM=true;
    app.enhancementConfig.presentation.mode=RT64::EnhancementConfiguration::Presentation::Mode::Console;
    app.enhancementConfig.presentation.removeBlackBorders=false;
    app.enhancementConfig.rect.fixRectLR=false;
    app.enhancementConfig.framebuffer.reinterpretFixULS=false;
    context->configure(context->prefs,true);
    context->overlay.attach();
    const auto setup=app.setup(context->window.thread_id);
    ensure(setup==RT64::Application::SetupResult::Success && app.device && app.swapChain && app.state &&
           app.interpreter && app.workloadQueue && app.presentQueue && app.shaderLibrary &&
           app.chosenGraphicsAPI==selected,"renderer device setup incomplete");
    context->generation.ready();
    if(context->generation.enabled())
        context->presentation.configure(app,context->prefs,false,true);
    context->overlay.init(app);
    if(api&0x100) {
        auto& prefs=context->prefs;
        const int actual=context->window.show(prefs);
        context->window.sync_mode(prefs,actual);
        const auto now=ticks();
        context->display_trial.start(prefs,{},now,false);
        if(context->display_trial.active() || prefs.display_fallback || requested_language!=prefs.game.language)
            context->save_at=now+250;
    }
    return context.release();
}
} // namespace

void* scooby_renderer_create_v2(uint8_t* ram,uint32_t bytes,const uint8_t* header,uint32_t api,uint32_t languages) {
    bool attempted=false;
    try {
        return create_renderer(ram,bytes,header,api,languages,false,attempted);
    } catch(const std::exception& error) {
        last_error=error.what();
        if(!attempted) return nullptr;
        // The first context has released its workers, swap chain and Vulkan
        // loader. A failed optional integration must not prevent startup.
        std::fprintf(stderr,"Retrying renderer without DLSS Frame Generation (%s)\n",last_error.c_str());
    }
    try {
        return create_renderer(ram,bytes,header,api,languages,true,attempted);
    } catch(const std::exception& error) { last_error=error.what(); return nullptr; }
}

SCOOBY_RENDER_API void scooby_renderer_frame_event_v1(void* opaque,caper::timing::Event kind,uint32_t list) noexcept {
    auto& c=*static_cast<Context*>(opaque);
    auto& capture=c.presentation.capture;
    if(kind==caper::timing::Event::suspend) {
        capture.reset();
        c.presentation.scenes.previous={};
    }
    if(kind==caper::timing::Event::submit && scooby::frontend::interpolate(c.prefs.game))
        capture.frames.submit(list);
#ifdef CAPER_HAS_DLSSG
    if(c.menu || c.display_trial.active() || c.cached_input.pause_requested || c.window.close_requested) {
        c.generation.pause();
        return;
    }
    c.generation.event(kind,list);
#endif
}

SCOOBY_RENDER_API bool scooby_renderer_scene_draw_v1(void* opaque,const caper::timing::Draw* draw) noexcept {
    auto& c=*static_cast<Context*>(opaque);
    auto& frames=c.presentation.capture.frames;
    if(!draw) return scooby::frontend::interpolate(c.prefs.game) &&
                    frames.begin(c.ram,c.header[0x3f^3]==1);
    frames.bind(c.ram,*draw);
    return true;
}

int scooby_renderer_task(void* opaque,const uint8_t* rsp,const uint32_t* vi,ScoobyRenderResult* result) {
    try {
        ensure(opaque && rsp && vi && result,"renderer task arguments invalid");
        auto& c=*static_cast<Context*>(opaque); auto& app=*c.app;
        ensure(beword(rsp+0xFC0)==1,"renderer received a non-graphics task");
        // The host may run audio and VI events while RT64 finishes the
        // previous intermediate images. Join before touching the next list.
        if(c.presentation.previous_interpolation) app.workloadQueue->waitForIdle();
        for(unsigned i=0;i<4096;++i) { c.dmem[i^3]=rsp[i]; c.imem[i^3]=rsp[i+4096]; }
        std::copy_n(vi,14,c.vi.begin()); c.mi=0;
        const auto text=beword(rsp+0xFD0)&0xFFFFFF, data=beword(rsp+0xFD8)&0xFFFFFF;
        const auto start=beword(rsp+0xFF0)&0xFFFFFF, length=beword(rsp+0xFF4);
        constexpr uint32_t ram_size=8*1024*1024;
        ensure(text<=ram_size-4096 && data<=ram_size-4096 && start<ram_size &&
               length && length<=ram_size-start && !(start&7),"graphics task descriptor bounds");
        app.interpreter->loadUCodeGBI(text,data,true);
        auto* gbi=app.interpreter->hleGBI;
        ensure(gbi && (gbi->ucode==RT64::GBIUCode::F3DEX2 || gbi->ucode==RT64::GBIUCode::L3DEX2),"unsupported graphics microcode");
        auto& state=*app.state;
        c.presentation.begin(app,c.prefs,c.ram,c.header[0x3f^3]==1,start);
        auto& capture=c.presentation.capture;
        const bool watch_scene=c.prefs.game.refresh!=0 || c.prefs.game.aspect!=0;
        state.displayListAddress=start; ++state.displayListCounter;
        state.checkRDRAM(); state.listProcessBegin();
        auto* dl=reinterpret_cast<RT64::DisplayList*>(c.ram+start);
        unsigned commands=0;
        while(dl) {
            const auto pointer=reinterpret_cast<uintptr_t>(dl), base=reinterpret_cast<uintptr_t>(c.ram);
            ensure(pointer>=base && pointer<=base+ram_size-8 && !((pointer-base)&7),"display-list pointer outside RDRAM");
            ensure(++commands<=1000000,"display-list command bound");
            const auto op=dl->w0>>24;
            // RT64's F3DEX2 DMA_IO handler intentionally does nothing. Admit no
            // task that needs it until an actual transfer model is implemented.
            ensure(op!=0xD6,"unsupported F3DEX2 DMA_IO command");
            if(op==0xE4 || op==0xE5) ensure(pointer<=base+ram_size-24,"texture rectangle command bounds");
            gbi=app.interpreter->hleGBI;
            ensure(gbi && (gbi->ucode==RT64::GBIUCode::F3DEX2 || gbi->ucode==RT64::GBIUCode::L3DEX2),"unsupported in-list microcode");
            auto function=gbi->map[op]; ensure(function!=nullptr,"unknown graphics opcode");
            if(watch_scene) {
                auto& scene=c.presentation.scenes.current;
                // Some rooms use the same fog as drawHudActors. Only the
                // command after the world view starts the HUD pass.
                if(scene.world && !scene.hud && dl->w0==0xDB080000 && dl->w1==0x3200CF00) {
#ifdef CAPER_HAS_DLSSG
                    if(c.generation.recording()) caper::dlssg::mark_hud(app);
#endif
                    scene.hud=true;
                }
                if(op==0xE9) {
                    c.presentation.finish(app,c.prefs);
#ifdef CAPER_HAS_DLSSG
                    if(c.generation.recording()) {
                        caper::dlssg::simulation_submit(state.workloadId+1,start);
                        caper::dlssg::capture_scene(app,scene.complete(),scene.shot);
                    }
#endif
                }
            }
            const bool camera=watch_scene && dl->w0==0xDA380005;
            const bool track=capture.frame && c.presentation.scenes.current.world &&
                !c.presentation.scenes.current.hud && (op==1 || op==2 || op==0xda || op==0xd8);
            auto& queue=*app.workloadQueue;
            if(track) capture.prepare(*state.rsp,queue.workloads[queue.writeCursor].drawData,dl->w0,dl->w1);
            function(&state,&dl);
            if(track) capture.complete(*state.rsp,queue.workloads[queue.writeCursor].drawData);
            if(camera) c.presentation.scenes.matrix(*state.rsp);
            if(dl) ++dl;
        }
        state.listProcessEnd(); state.spInterrupt();
        // Full sync already completed render-to-RAM. The workload ID is
        // released when the first image is ready for the next VI.
        app.workloadQueue->waitForWorkloadId(state.workloadId);
        if(!c.presentation.previous_interpolation) app.workloadQueue->waitForIdle();
        if(c.launcher) {
            const std::scoped_lock lock(app.sharedQueueResources->configurationMutex);
            scooby::frontend::write(c.launcher->render_scale_x100,int32_t(app.sharedQueueResources->resolutionScale.y*100.0f));
        }
        *result={}; result->abi=1; result->gbi=uint32_t(gbi->ucode); result->commands=commands; result->interrupts=c.mi;
        result->address=state.rdp->colorImage.address;
        if(auto* fb=state.framebufferManager.find(result->address)) {
            result->width=fb->width; result->height=fb->height; result->pixel_size=fb->siz;
        }
        c.scene_buffer=c.presentation.previous_interpolation && c.presentation.scenes.current.complete() &&
                       result->width==480 && result->height==240 ? result->address : 0;
        return 1;
    } catch(const std::exception& error) {
        if(opaque) static_cast<Context*>(opaque)->generation.pause();
        last_error=error.what();
        return 0;
    }
}
int scooby_renderer_present(void* opaque,const uint32_t* vi) {
    try {
        ensure(opaque && vi,"renderer present arguments invalid");
        auto& c=*static_cast<Context*>(opaque); std::copy_n(vi,14,c.vi.begin());
        c.present(); return 1;
    } catch(const std::exception& error) { last_error=error.what(); return 0; }
}
int scooby_renderer_destroy(void* opaque) {
    try { delete static_cast<Context*>(opaque); return 1; }
    catch(const std::exception& error) { last_error=error.what(); return 0; }
}
const char* scooby_renderer_error() { return last_error.c_str(); }
int scooby_renderer_input_v2(void* opaque,ScoobyInputSample* sample) {
    try {
        if(!opaque || !sample) return 0;
        auto& c=*static_cast<Context*>(opaque);
        const auto now=ticks();
        if(now-c.last_input_poll>=8) c.poll(now);
        *sample=c.cached_input;
        sample->close_requested=c.window.close_requested || scooby::frontend::read(c.launcher->stop);
        scooby::frontend::write(c.launcher->last_buttons,sample->buttons);
        scooby::frontend::write(c.launcher->last_stick_x,sample->stick_x);
        scooby::frontend::write(c.launcher->last_stick_y,sample->stick_y);
        return 1;
    } catch(const std::exception& error) { last_error=error.what();return 0; }
}
uintptr_t scooby_renderer_window(void* opaque) {
    return opaque?reinterpret_cast<uintptr_t>(static_cast<Context*>(opaque)->window.handle):0;
}
