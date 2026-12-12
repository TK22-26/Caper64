// Native presentation and input for Caper64.
#define SCOOBY_RENDERER_EXPORT
#include "renderer_bridge.h"
#include "hle/rt64_application.h"
#include "scooby/frontend_input.hpp"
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
#ifdef _WIN32
struct Window {
    scooby::frontend::Channel* launcher=nullptr;
    std::array<std::atomic<bool>,256> key_states{};
    HWND handle=nullptr;
    DWORD thread_id=0;
    std::thread owner;
    std::atomic<bool> close_requested{false};
    static LRESULT CALLBACK procedure(HWND h,UINT m,WPARAM w,LPARAM l) {
        if(m==WM_NCCREATE) SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
        auto* self=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(self) {
            if(m==WM_LBUTTONDOWN) SetFocus(h);
            if(self->launcher && *self->launcher && (m==WM_KEYDOWN || m==WM_SYSKEYDOWN)) {
                unsigned command=0;
                if(w==VK_ESCAPE || w==VK_F10) command=scooby::frontend::Menu;
                else if(w==VK_F11) command=scooby::frontend::Fullscreen;
                else if(w=='M' && (GetKeyState(VK_CONTROL)&0x8000)) command=scooby::frontend::Mute;
                if(command) {
                    if(!(l&(1L<<30))) PostMessageW(GetAncestor(h,GA_ROOT),scooby::frontend::command_message,command,0);
                    return 0;
                }
            }
            if(m==WM_CLOSE || (m==WM_KEYDOWN && w==VK_ESCAPE)) { self->close_requested=true; return 0; }
            if(m==WM_APP+1) { DestroyWindow(h); return 0; }
            if(m==WM_KILLFOCUS) for(auto& k:self->key_states) k=false;
            if(w<256 && m==WM_KEYDOWN) self->key_states[w]=true;
            if(w<256 && m==WM_KEYUP) self->key_states[w]=false;
        }
        if(m==WM_DESTROY) { PostQuitMessage(0); return 0; }
        return DefWindowProcW(h,m,w,l);
    }
    explicit Window(scooby::frontend::Channel* channel):launcher(channel) {
        launcher->open_environment();
        std::promise<HWND> ready; auto future=ready.get_future();
        owner=std::thread([this,ready=std::move(ready)]() mutable {
            const auto instance=GetModuleHandleW(nullptr);
            WNDCLASSW cls{}; cls.hInstance=instance; cls.lpfnWndProc=procedure;
            cls.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
            cls.lpszClassName=L"Caper64RenderWindow"; thread_id=GetCurrentThreadId();
            if(!RegisterClassW(&cls)) { ready.set_value(nullptr); return; }
            HWND parent=*launcher?reinterpret_cast<HWND>((*launcher)->parent_window):nullptr;
            const DWORD style=parent?WS_CHILD|WS_CLIPSIBLINGS:WS_OVERLAPPEDWINDOW;
            RECT size{0,0,640,480};
            if(parent) GetClientRect(parent,&size); else AdjustWindowRect(&size,style,FALSE);
            auto h=CreateWindowExW(0,cls.lpszClassName,L"Caper64",style,
                                  0,0,size.right-size.left,size.bottom-size.top,parent,nullptr,instance,this);
            ready.set_value(h);
            if(h) { MSG msg{}; while(GetMessageW(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); } }
            UnregisterClassW(cls.lpszClassName,instance);
        });
        handle=future.get();
        if(!handle) { owner.join(); throw std::runtime_error("Could not create the game window"); }
    }
    ~Window() { if(handle) PostMessageW(handle,WM_APP+1,0,0); if(owner.joinable()) owner.join(); }
    void show() const {
        ShowWindow(handle,SW_SHOW);
        if(*launcher) PostMessageW(GetAncestor(handle,GA_ROOT),scooby::frontend::attach_message,
                                   reinterpret_cast<WPARAM>(handle),0);
        else SetForegroundWindow(handle);
    }
    bool focused() const { return GetForegroundWindow()==GetAncestor(handle,GA_ROOT); }
    void poll_events() {}
    void clear_keys() { for(auto& k:key_states) k=false; }
    scooby::frontend::Input input(const scooby::frontend::Settings& settings,bool& connected) const {
        std::array<bool,256> keys{};
        for(unsigned i=0;i<keys.size();++i) keys[i]=key_states[i].load();
        XINPUT_STATE pad{};
        if(settings.device!=0) {
            for(unsigned index=0;index<4;++index) {
                if(settings.device>0 && index!=unsigned(settings.device-1)) continue;
                if(XInputGetState(index,&pad)==ERROR_SUCCESS) { connected=true; break; }
            }
        }
        return scooby::frontend::map_input(settings,keys,connected?&pad.Gamepad:nullptr);
    }
};
#else
struct Window {
    SDL_Window* handle=nullptr;
    uint32_t thread_id=0;
    SDL_GameController* pad=nullptr;
    bool close_requested=false, scan_pads=true;
    explicit Window(scooby::frontend::Channel* launcher) {
        launcher->open_environment();
        const auto& prefs=launcher->preferences();
        if(SDL_InitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0)
            throw std::runtime_error(SDL_GetError());
        auto flags=SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE|SDL_WINDOW_VULKAN|SDL_WINDOW_ALLOW_HIGHDPI;
        if(prefs.fullscreen) flags|=SDL_WINDOW_FULLSCREEN_DESKTOP;
        handle=SDL_CreateWindow("Caper64",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,prefs.width,prefs.height,flags);
        if(!handle) {
            std::string error=SDL_GetError();
            SDL_QuitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER);
            throw std::runtime_error(error);
        }
        SDL_SetWindowMinimumSize(handle,320,240);
        thread_id=SDL_ThreadID();
    }
    ~Window() {
        if(pad) SDL_GameControllerClose(pad);
        SDL_DestroyWindow(handle);
        SDL_QuitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER);
    }
    void show() const { SDL_ShowWindow(handle); }
    bool focused() const { return SDL_GetKeyboardFocus()==handle; }
    void clear_keys() {}
    void poll_events() {
        SDL_Event event{};
        while(SDL_PollEvent(&event)) {
            if(event.type==SDL_QUIT ||
               (event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_CLOSE))
                close_requested=true;
            if(event.type==SDL_KEYDOWN && !event.key.repeat) {
                if(event.key.keysym.sym==SDLK_ESCAPE) close_requested=true;
                if(event.key.keysym.sym==SDLK_F11)
                    SDL_SetWindowFullscreen(handle,(SDL_GetWindowFlags(handle)&SDL_WINDOW_FULLSCREEN)?0:SDL_WINDOW_FULLSCREEN_DESKTOP);
            }
            if(event.type==SDL_CONTROLLERDEVICEADDED || event.type==SDL_CONTROLLERDEVICEREMOVED)
                scan_pads=true;
        }
    }
    scooby::frontend::Input input(const scooby::frontend::Settings& settings,bool& connected) {
        if(scan_pads) {
            scan_pads=false;
            if(pad) { SDL_GameControllerClose(pad); pad=nullptr; }
            if(settings.device!=0) {
                int slot=0;
                for(int i=0;i<SDL_NumJoysticks() && slot<4;++i) {
                    if(!SDL_IsGameController(i)) continue;
                    ++slot;
                    if(settings.device>0 && settings.device!=slot) continue;
                    pad=SDL_GameControllerOpen(i);
                    if(pad) break;
                }
            }
        }
        std::array<bool,256> keys{};
        int count=0;
        const auto* pressed=SDL_GetKeyboardState(&count);
        for(int i=1;i<count;++i) if(pressed[i]) {
            const int key=scooby::frontend::key_code(SDL_GetKeyFromScancode(SDL_Scancode(i)));
            if(key) keys[key]=true;
        }
        connected=pad && SDL_GameControllerGetAttached(pad);
        const auto state=scooby::frontend::poll_pad(pad);
        return scooby::frontend::map_input(settings,keys,connected?&state:nullptr);
    }
};
#endif
struct Context {
    scooby::frontend::Channel launcher;
    Window window{&launcher};
    scooby::frontend::Settings settings;
    int32_t settings_serial=-1;
    uint64_t last_settings_poll=0;
    uint64_t last_input_poll=0;
    ScoobyInputSample cached_input{};
    uint8_t* ram=nullptr;
    std::array<uint8_t,64> header{};
    std::array<uint8_t,4096> dmem{},imem{};
    std::array<uint32_t,8> dpc{};
    std::array<uint32_t,14> vi{};
    uint32_t mi=0;
    std::unique_ptr<RT64::Application> app;
    ~Context() { if(app) app->end(); }
    void configure(bool initial=false) {
        if(!launcher) return;
        const auto now=ticks();
        if(!initial && now-last_settings_poll<16) return;
        last_settings_poll=now;
        const auto serial=scooby::frontend::read(launcher->settings_serial);
        if(serial==settings_serial) return;
        const auto next=launcher.snapshot();
        const bool changed=next.resolution!=settings.resolution || next.filtering!=settings.filtering;
        settings=next; settings_serial=serial;
        auto& user=app->userConfig;
        user.resolution=next.resolution==0?RT64::UserConfiguration::Resolution::Original:
            next.resolution==1?RT64::UserConfiguration::Resolution::WindowIntegerScale:RT64::UserConfiguration::Resolution::Manual;
        user.resolutionMultiplier=double(std::max(next.resolution,1));
        user.filtering=next.filtering==0?RT64::UserConfiguration::Filtering::AntiAliasedPixelScaling:
            next.filtering==1?RT64::UserConfiguration::Filtering::Linear:RT64::UserConfiguration::Filtering::Nearest;
        if(!initial && changed) app->updateUserConfig(true);
        scooby::frontend::write(launcher->applied_serial,serial);
    }
};
uint32_t beword(const uint8_t* bytes) {
    return uint32_t(bytes[0])<<24|uint32_t(bytes[1])<<16|uint32_t(bytes[2])<<8|bytes[3];
}
}
void* scooby_renderer_create(uint8_t* ram,uint32_t bytes,const uint8_t* header,uint32_t api) {
    try {
        ensure(ram && header && bytes==8*1024*1024 && !(api&~0x101u),"renderer ABI arguments invalid");
        ensure((api&1)!=0,"Caper64 requires Vulkan");
        auto context=std::make_unique<Context>(); context->ram=ram;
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
        context->configure(true);
        const auto setup=app.setup(context->window.thread_id);
        ensure(setup==RT64::Application::SetupResult::Success && app.device && app.swapChain && app.state &&
               app.interpreter && app.workloadQueue && app.presentQueue && app.shaderLibrary &&
               app.chosenGraphicsAPI==selected,"renderer device setup incomplete");
        if(api&0x100) context->window.show();
        return context.release();
    } catch(const std::exception& error) { last_error=error.what(); return nullptr; }
}
int scooby_renderer_task(void* opaque,const uint8_t* rsp,const uint32_t* vi,ScoobyRenderResult* result) {
    try {
        ensure(opaque && rsp && vi && result,"renderer task arguments invalid");
        auto& c=*static_cast<Context*>(opaque); auto& app=*c.app;
        ensure(beword(rsp+0xFC0)==1,"renderer received a non-graphics task");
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
            function(&state,&dl);
            if(dl) ++dl;
        }
        state.listProcessEnd(); state.spInterrupt();
        // Render-to-RAM full-sync waits for GPU readback before returning.
        app.workloadQueue->waitForWorkloadId(state.workloadId);
        app.workloadQueue->waitForIdle();
        if(c.launcher) {
            const std::scoped_lock lock(app.sharedQueueResources->configurationMutex);
            scooby::frontend::write(c.launcher->render_scale_x100,int32_t(app.sharedQueueResources->resolutionScale.y*100.0f));
        }
        *result={}; result->abi=1; result->gbi=uint32_t(gbi->ucode); result->commands=commands; result->interrupts=c.mi;
        result->address=state.rdp->colorImage.address;
        if(auto* fb=state.framebufferManager.find(result->address)) {
            result->width=fb->width; result->height=fb->height; result->pixel_size=fb->siz;
        }
        return 1;
    } catch(const std::exception& error) { last_error=error.what(); return 0; }
}
int scooby_renderer_present(void* opaque,const uint32_t* vi) {
    try {
        ensure(opaque && vi,"renderer present arguments invalid");
        auto& c=*static_cast<Context*>(opaque); std::copy_n(vi,14,c.vi.begin());
        c.app->updateScreen(); return 1;
    } catch(const std::exception& error) { last_error=error.what(); return 0; }
}
int scooby_renderer_destroy(void* opaque) {
    try { delete static_cast<Context*>(opaque); return 1; }
    catch(const std::exception& error) { last_error=error.what(); return 0; }
}
const char* scooby_renderer_error() { return last_error.c_str(); }
int scooby_renderer_input(void* opaque,ScoobyInputSample* sample) {
    try {
        if(!opaque || !sample) return 0;
        auto& c=*static_cast<Context*>(opaque);
        auto& window=c.window;
        c.configure();
        const auto now=ticks();
        if(now-c.last_input_poll>=8) {
            c.last_input_poll=now;
            window.poll_events();
            if(!window.focused() || (c.launcher && scooby::frontend::read(c.launcher->capture))) {
                c.cached_input={};
                window.clear_keys();
            } else {
                bool connected=false;
                const auto input=window.input(c.settings,connected);
                c.cached_input={input.buttons,input.x,input.y,0,0};
                if(c.launcher) scooby::frontend::write(c.launcher->gamepad_connected,connected);
            }
        }
        *sample=c.cached_input;
        sample->close_requested=window.close_requested;
#ifndef _WIN32
        sample->pause_requested=c.launcher.preferences().pause_inactive && !window.focused();
#endif
        if(c.launcher) {
            if(scooby::frontend::read(c.launcher->stop) || !c.launcher.owner_alive()) sample->close_requested=1;
            scooby::frontend::write(c.launcher->last_buttons,sample->buttons);
            scooby::frontend::write(c.launcher->last_stick_x,sample->stick_x);
            scooby::frontend::write(c.launcher->last_stick_y,sample->stick_y);
        }
        return 1;
    } catch(const std::exception& error) { last_error=error.what();return 0; }
}
uintptr_t scooby_renderer_window(void* opaque) {
    return opaque?reinterpret_cast<uintptr_t>(static_cast<Context*>(opaque)->window.handle):0;
}
