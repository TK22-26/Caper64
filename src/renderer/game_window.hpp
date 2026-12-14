#pragma once

#include "scooby/frontend_input.hpp"
#include "scooby/display_modes.hpp"
#ifdef _WIN32
#include "scooby/windows_controllers.hpp"
#ifdef CAPER_HAS_DLSSG
#include "dlssg/streamline.hpp"
#endif
#else
#include "scooby/linux_window.hpp"
#endif
#include <atomic>
#include <future>
#include <mutex>
#include <thread>

namespace caper {
using Preferences = scooby::launcher::Preferences;
using Gamepad = scooby::frontend::Gamepad;

// OS events and gamepad polling belong to the game. The presentation worker
// receives snapshots, never a window pointer or a live platform event.
struct Controls {
    std::array<bool,256> keys{};
    Gamepad pad{};
    bool connected=false; // Selected for gameplay. A menu-only pad can still supply buttons.
    scooby::frontend::PadFamily family=scooby::frontend::PadFamily::none;
    float mouse_x=-1, mouse_y=-1, wheel=0;
    bool click=false;
    uint32_t buttons() const {
        uint32_t mask=0;
        for(int i=0;i<22;++i)
            if(scooby::frontend::pad_pressed(pad,i+1)) mask|=1u<<i;
        return mask;
    }
};

struct Window {
    std::atomic<bool> close_requested{false};
    std::atomic<uint32_t> resized{0};
    // An explicit change can fail while the old exclusive mode is still
    // active. Keep the old dimensions in that case, even for a size-only edit.
    std::atomic<bool> retained_display{false};
    static void sync_mode(Preferences& p,int actual) {
        p.display_fallback=actual!=p.window_mode();
        // A rejected custom size would otherwise prevent the player from
        // selecting Fullscreen again to reach the resolution setting.
        if(p.display_fallback && p.window_mode()==2)p.display_width=p.display_height=0;
        p.window_mode(actual);
    }
    void new_size(int w,int h) {
        if(w>=640 && w<=7680 && h>=480 && h<=4320)
            resized=(uint32_t(w)<<16)|uint32_t(h);
    }
#ifdef _WIN32
    HWND handle=nullptr;
    DWORD thread_id=0;
    std::thread owner;
    std::mutex event_mutex;
    Controls current,pressed;
    scooby::frontend::WindowsControllers controllers;
    bool fullscreen=false;
    WINDOWPLACEMENT previous{sizeof(WINDOWPLACEMENT)};

    // Sent only within this process to the HWND created by this instance.
    static constexpr UINT show_game=WM_APP+1, set_mode=WM_APP+2, finish=WM_APP+3;
    static constexpr DWORD normal=WS_OVERLAPPEDWINDOW;
    static constexpr DWORD borderless=WS_POPUP;
    static RECT frame(int w,int h,UINT dpi) {
        RECT r{0,0,w,h};
        AdjustWindowRectExForDpi(&r,normal,FALSE,0,dpi);
        return r;
    }
    // One temporary display mode, owned exclusively by the window thread.
    // CDS_FULLSCREEN never changes the user's saved desktop settings.
    int mode=0,display_width=0,display_height=0;
    bool changed_display=false;
    std::atomic<bool> display_lost{false};
    DEVMODEW desktop{};
    MONITORINFOEXW screen{};
    void restore_display() {
        if(!changed_display) return;
        if(ChangeDisplaySettingsExW(screen.szDevice,&desktop,nullptr,0,nullptr)==DISP_CHANGE_SUCCESSFUL ||
           ChangeDisplaySettingsExW(screen.szDevice,nullptr,nullptr,0,nullptr)==DISP_CHANGE_SUCCESSFUL)
            changed_display=false;
    }
    void fit_screen(HWND h) {
        const auto r=scooby::frontend::monitor_info(h).rcMonitor;
        SetWindowPos(h,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,
                     SWP_FRAMECHANGED|SWP_NOACTIVATE);
    }
    bool enter_display(HWND h) {
        screen=scooby::frontend::monitor_info(h);
        desktop={};desktop.dmSize=sizeof(desktop);
        if(!screen.szDevice[0] || !EnumDisplaySettingsW(screen.szDevice,ENUM_CURRENT_SETTINGS,&desktop))
            return false;
        DEVMODEW chosen=desktop;
        if(display_width && (int(desktop.dmPelsWidth)!=display_width || int(desktop.dmPelsHeight)!=display_height)) {
            DEVMODEW candidate{};candidate.dmSize=sizeof(candidate);
            bool found=false;
            for(DWORD i=0;EnumDisplaySettingsW(screen.szDevice,i,&candidate);++i) {
                if(int(candidate.dmPelsWidth)!=display_width || int(candidate.dmPelsHeight)!=display_height ||
                   candidate.dmBitsPerPel!=desktop.dmBitsPerPel || (candidate.dmDisplayFlags&DM_INTERLACED)) continue;
                if(!found || candidate.dmDisplayFrequency>chosen.dmDisplayFrequency) chosen=candidate;
                found=true;
                if(candidate.dmDisplayFrequency==desktop.dmDisplayFrequency) { chosen=candidate;break; }
            }
            if(!found)return false;
        }
        if(ChangeDisplaySettingsExW(screen.szDevice,&chosen,nullptr,CDS_TEST,nullptr)!=DISP_CHANGE_SUCCESSFUL ||
           ChangeDisplaySettingsExW(screen.szDevice,&chosen,nullptr,CDS_FULLSCREEN,nullptr)!=DISP_CHANGE_SUCCESSFUL)
            return false;
        changed_display=true;
        return true;
    }
    int change_mode(HWND h,int requested,int width,int height) {
        display_lost=false;
        retained_display=false;
        if(!fullscreen && requested) GetWindowPlacement(h,&previous);
        const bool was_full=fullscreen;
        restore_display();
        if(changed_display) {
            // Both restore calls failed. Preserve the original desktop for a
            // later retry instead of mistaking the game mode for the desktop.
            retained_display=true;
            return mode;
        }
        mode=requested;
        fullscreen=mode!=0;
        if(fullscreen) {
            if(!was_full)SetWindowLongPtrW(h,GWL_STYLE,borderless|WS_VISIBLE);
            if(mode==2) {
                display_width=width;display_height=height;
                if(!enter_display(h)) mode=1;
            }
            fit_screen(h);
        } else {
            if(was_full) {
                SetWindowLongPtrW(h,GWL_STYLE,normal|WS_VISIBLE);
                SetWindowPlacement(h,&previous);
                SetWindowPos(h,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
            }
            if(width && height) {
                if(IsZoomed(h)) ShowWindow(h,SW_RESTORE);
                const auto r=frame(width,height,GetDpiForWindow(h));
                const auto area=scooby::frontend::monitor_info(h).rcWork;
                int w=std::min(r.right-r.left,area.right-area.left);
                int ht=std::min(r.bottom-r.top,area.bottom-area.top);
                RECT current{};GetWindowRect(h,&current);
                SetWindowPos(h,nullptr,std::clamp(current.left,area.left,area.right-w),
                    std::clamp(current.top,area.top,area.bottom-ht),w,ht,SWP_NOZORDER|SWP_NOACTIVATE);
            }
            // The initial placement or an older saved placement can be
            // clamped to the work area even without a manual resize.
            RECT client{};
            if(!IsZoomed(h) && GetClientRect(h,&client))new_size(client.right,client.bottom);
        }
        return mode;
    }
    static LRESULT CALLBACK procedure(HWND h,UINT m,WPARAM w,LPARAM l) {
        if(m==WM_NCCREATE)
            SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
        auto* self=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(!self) return DefWindowProcW(h,m,w,l);
#ifdef CAPER_HAS_DLSSG
        if(dlssg::latency_message(m)) return 0;
#endif
        switch(m) {
        case show_game:
            ShowWindow(h,SW_SHOWNORMAL);
            SetForegroundWindow(h);
            SetFocus(h);
            [[fallthrough]];
        case set_mode:
            return self->change_mode(h,int(w),LOWORD(l),HIWORD(l));
        case WM_ACTIVATEAPP:
            // Defer display calls until the focus transition has unwound.
            PostMessageW(h,WM_APP+4,0,0);
            break;
        case WM_APP+4:
            if(self->mode==2) {
                if(GetForegroundWindow()!=h) self->restore_display();
                else if(!self->changed_display) {
                    if(!self->enter_display(h)) {
                        self->mode=1;
                        self->display_lost=true;
                    }
                    self->fit_screen(h);
                }
            }
            return 0;
        case finish: self->mode=0;self->restore_display();DestroyWindow(h);return 0;
        case WM_CLOSE: self->close_requested=true; return 0;
        case WM_DESTROY: self->restore_display();PostQuitMessage(0);return 0;
        case WM_ERASEBKGND: return 1;
        case WM_GETMINMAXINFO: {
            if(!self->fullscreen) {
                const auto r=frame(640,480,GetDpiForWindow(h));
                reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize={r.right-r.left,r.bottom-r.top};
            }
            return 0;
        }
        case WM_EXITSIZEMOVE: {
            RECT r{};
            if(!self->fullscreen && !IsZoomed(h) && GetClientRect(h,&r))
                self->new_size(r.right,r.bottom);
            return 0;
        }
        case WM_DPICHANGED: {
            const auto& r=*reinterpret_cast<const RECT*>(l);
            if(!self->fullscreen)
                SetWindowPos(h,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
            return 0;
        }
        case WM_KILLFOCUS: {
            const std::scoped_lock lock(self->event_mutex);
            self->current={}; self->pressed={};
            break;
        }
        case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_KEYUP: case WM_SYSKEYUP: {
            const bool down=m==WM_KEYDOWN || m==WM_SYSKEYDOWN;
            if(w<256) {
                const std::scoped_lock lock(self->event_mutex);
                self->current.keys[w]=down;
                if(down && !(l&(1L<<30))) self->pressed.keys[w]=true;
            }
            if(w==VK_F10 || w==VK_F11 || w==VK_ESCAPE || w==VK_RETURN) return 0;
            break;
        }
        case WM_LBUTTONDOWN:
            SetFocus(h);
            SetCapture(h);
            {
                const std::scoped_lock lock(self->event_mutex);
                self->current.click=self->pressed.click=true;
            }
            return 0;
        case WM_LBUTTONUP:
            if(GetCapture()==h) ReleaseCapture();
            [[fallthrough]];
        case WM_CAPTURECHANGED: {
            const std::scoped_lock lock(self->event_mutex);
            self->current.click=false;
            return 0;
        }
        case WM_MOUSEWHEEL: {
            const std::scoped_lock lock(self->event_mutex);
            self->current.wheel+=float(GET_WHEEL_DELTA_WPARAM(w))/WHEEL_DELTA;
            return 0;
        }
        }
        return DefWindowProcW(h,m,w,l);
    }
    explicit Window(scooby::frontend::Channel& channel) {
        channel.open_environment();
        controllers.open();
        std::promise<HWND> ready;
        auto future=ready.get_future();
        owner=std::thread([this,prefs=channel.preferences(),ready=std::move(ready)]() mutable {
            const auto instance=GetModuleHandleW(nullptr);
            WNDCLASSEXW cls{sizeof(WNDCLASSEXW)};
            cls.hInstance=instance;
            cls.lpfnWndProc=procedure;
            cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
            cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
            cls.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,
                GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED));
            cls.lpszClassName=L"Caper64RenderWindow";
            thread_id=GetCurrentThreadId();
            if(!RegisterClassExW(&cls)) { ready.set_value(nullptr); return; }
            RECT area{};
            SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
            const auto r=frame(prefs.width,prefs.height,GetDpiForSystem());
            const int width=std::min(r.right-r.left,area.right-area.left);
            const int height=std::min(r.bottom-r.top,area.bottom-area.top);
            HWND h=CreateWindowExW(0,cls.lpszClassName,L"Caper64",normal,
                (area.left+area.right-width)/2,(area.top+area.bottom-height)/2,
                width,height,nullptr,nullptr,instance,this);
            ready.set_value(h);
            if(h) {
                MSG msg{};
                while(GetMessageW(&msg,nullptr,0,0)>0) {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }
            }
            UnregisterClassW(cls.lpszClassName,instance);
        });
        handle=future.get();
        if(!handle) { owner.join(); throw std::runtime_error("Could not create the game window"); }
    }
    ~Window() {
        PostMessageW(handle,finish,0,0);
        owner.join();
    }
    int show(const Preferences& p) const {
        return int(SendMessageW(handle,show_game,p.window_mode(),
            p.window_mode()==2?MAKELPARAM(p.display_width,p.display_height):0));
    }
    bool focused() const { return GetForegroundWindow()==handle && !IsIconic(handle); }
    void reconnect_controller() { controllers.reconnect(); }
    void stop_rumble() { controllers.stop_rumble(); }
    void rumble(int device,uint16_t low,uint16_t high,uint32_t ms) {
        controllers.rumble(device,low,high,ms);
    }
    int apply(const Preferences& p,bool resize) {
        return int(SendMessageW(handle,set_mode,p.window_mode(),p.window_mode()==2?
            MAKELPARAM(p.display_width,p.display_height):resize?MAKELPARAM(p.width,p.height):0));
    }
    Controls poll(int device) {
        Controls result;
        {
            const std::scoped_lock lock(event_mutex);
            result=current;
            for(size_t i=1;i<256;i++) result.keys[i]|=pressed.keys[i];
            result.click|=pressed.click;
            current.wheel=0;
            pressed={};
        }
        POINT pt{};
        RECT area{};
        if(GetCursorPos(&pt) && ScreenToClient(handle,&pt) && GetClientRect(handle,&area) && area.right && area.bottom) {
            result.mouse_x=float(pt.x)/area.right;
            result.mouse_y=float(pt.y)/area.bottom;
        }
        controllers.update();
        const auto sample=controllers.poll_menu(device);
        result.pad=sample.pad;
        result.connected=sample.selected_connected;
        if(result.connected) result.family=controllers.family(device);
        return result;
    }
#else
    SDL_Window* handle=nullptr;
    uint32_t thread_id=0;
    scooby::frontend::SdlPad pad;
    int current_device=-2;
    bool rumbling=false;
    scooby::frontend::PadFamily family=scooby::frontend::PadFamily::none;
    bool fullscreen=false;
    explicit Window(scooby::frontend::Channel& channel) {
        channel.open_environment();
        const auto& prefs=channel.preferences();
        scooby::linux_window::set_identity();
        // The game filters input after polling, including pause on focus loss.
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
        if(SDL_InitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0)
            throw std::runtime_error(SDL_GetError());
        const auto flags=SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE|SDL_WINDOW_VULKAN|SDL_WINDOW_ALLOW_HIGHDPI;
        handle=SDL_CreateWindow("Caper64",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,prefs.width,prefs.height,flags);
        if(!handle) {
            std::string error=SDL_GetError();
            SDL_QuitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER);
            throw std::runtime_error(error);
        }
        scooby::linux_window::set_icon(handle);
        SDL_SetWindowMinimumSize(handle,640,480);
        thread_id=SDL_ThreadID();
    }
    ~Window() {
        stop_rumble();
        pad.reset();
        SDL_DestroyWindow(handle);
        SDL_QuitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER);
    }
    int show(const Preferences& p) {
        SDL_ShowWindow(handle);
        const auto actual=apply(p,false);
        SDL_RaiseWindow(handle);
        return actual;
    }
    bool focused() const { return SDL_GetKeyboardFocus()==handle && !(SDL_GetWindowFlags(handle)&SDL_WINDOW_MINIMIZED); }
    void reconnect_controller() { stop_rumble(); pad.reset(); current_device=-2; }
    void stop_rumble() {
        if(pad.get() && rumbling) SDL_GameControllerRumble(pad.get(),0,0,0);
        rumbling=false;
    }
    void rumble(int device,uint16_t low,uint16_t high,uint32_t ms) {
        if(pad.selected_connected() && device==current_device)
            rumbling=SDL_GameControllerRumble(pad.get(),low,high,ms)==0;
    }
    int apply(const Preferences& p,bool resize) {
        const bool had_focus=focused();
        retained_display=false;
        auto target=p.window_mode();
        if(target==2) {
            SDL_DisplayMode mode{};
            int index=SDL_GetWindowDisplayIndex(handle);
            if(SDL_GetDesktopDisplayMode(index,&mode)!=0)target=1;
            if(target==2 && p.display_width) {
                SDL_DisplayMode wanted=mode;
                wanted.w=p.display_width;wanted.h=p.display_height;
                if(!SDL_GetClosestDisplayMode(index,&wanted,&mode) ||
                   mode.w!=wanted.w || mode.h!=wanted.h)target=1;
            }
            if(target==2 && (SDL_SetWindowDisplayMode(handle,&mode)!=0 ||
                              SDL_SetWindowFullscreen(handle,SDL_WINDOW_FULLSCREEN)!=0))target=1;
        }
        if(target!=2 && SDL_SetWindowFullscreen(handle,target?SDL_WINDOW_FULLSCREEN_DESKTOP:0)!=0) {
            if(SDL_SetWindowFullscreen(handle,0)==0)target=0;
            else {
                // The window manager refused both the requested change and
                // the windowed fallback. Read back the actual fullscreen flags.
                auto flags=SDL_GetWindowFlags(handle)&SDL_WINDOW_FULLSCREEN_DESKTOP;
                target=flags==SDL_WINDOW_FULLSCREEN_DESKTOP ? 1 : (flags&SDL_WINDOW_FULLSCREEN ? 2 : 0);
                retained_display=target==2;
            }
        }
        fullscreen=target!=0;
        if(!fullscreen && resize)SDL_SetWindowSize(handle,p.width,p.height);
        // X11 may temporarily unmap the window. Never steal focus back
        // after an Alt+Tab while the player is using the controller.
        if(had_focus) {
            SDL_RaiseWindow(handle);
            SDL_SetWindowInputFocus(handle);
        }
        return target;
    }
    Controls poll(int device) {
        Controls result;
        SDL_Event e{};
        bool size_changed=false;
        while(SDL_PollEvent(&e)) {
            switch(e.type) {
            case SDL_QUIT: close_requested=true; break;
            case SDL_WINDOWEVENT:
                if(e.window.windowID!=SDL_GetWindowID(handle)) break;
                if(e.window.event==SDL_WINDOWEVENT_CLOSE) close_requested=true;
                if(e.window.event==SDL_WINDOWEVENT_RESIZED || e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)
                    size_changed=true;
                break;
            case SDL_KEYDOWN:
                if(!e.key.repeat) result.keys[scooby::frontend::key_code(e.key.keysym.sym)]=true;
                break;
            case SDL_MOUSEBUTTONDOWN: if(e.button.button==SDL_BUTTON_LEFT) result.click=true; break;
            case SDL_MOUSEWHEEL: result.wheel+=float(e.wheel.y); break;
            case SDL_CONTROLLERDEVICEADDED: case SDL_CONTROLLERDEVICEREMOVED:
            case SDL_CONTROLLERDEVICEREMAPPED: current_device=-2; break;
            }
        }
        if(current_device!=device || (pad.get() && !pad.attached())) {
            current_device=device;
            stop_rumble();
            pad.connect(device);
            family=pad.family();
        }
        int count=0;
        const auto* down=SDL_GetKeyboardState(&count);
        for(int i=1;i<count;++i) if(down[i])
            result.keys[scooby::frontend::key_code(SDL_GetKeyFromScancode(SDL_Scancode(i)))]=true;
        result.keys[0]=false;
        int x=0,y=0,w=0,h=0;
        const auto pointer=SDL_GetMouseState(&x,&y);
        SDL_GetWindowSize(handle,&w,&h);
        // A fullscreen transition can queue several stale dimensions.
        if(size_changed && !fullscreen && !(SDL_GetWindowFlags(handle)&(SDL_WINDOW_MAXIMIZED|SDL_WINDOW_MINIMIZED)))
            new_size(w,h);
        if(w && h) {
            result.mouse_x=float(x)/w;
            result.mouse_y=float(y)/h;
        }
        result.click|=(pointer&SDL_BUTTON(SDL_BUTTON_LEFT))!=0;
        const auto sample=pad.sample();
        result.pad=sample.pad;
        result.connected=sample.selected_connected;
        if(result.connected)result.family=family;
        return result;
    }
#endif
};
} // namespace caper
