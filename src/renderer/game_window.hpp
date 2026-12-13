#pragma once

#include "scooby/frontend_input.hpp"
#ifdef _WIN32
#include "scooby/windows_controllers.hpp"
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
    bool connected=false;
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
    void change_mode(HWND h,bool enable,int width,int height) {
        if(enable!=fullscreen) {
            if(enable) {
                GetWindowPlacement(h,&previous);
                MONITORINFO monitor{sizeof(MONITORINFO)};
                GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&monitor);
                const auto& r=monitor.rcMonitor;
                fullscreen=true;
                SetWindowLongPtrW(h,GWL_STYLE,borderless|WS_VISIBLE);
                SetWindowPos(h,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,
                             SWP_FRAMECHANGED|SWP_NOACTIVATE);
            } else {
                fullscreen=false;
                SetWindowLongPtrW(h,GWL_STYLE,normal|WS_VISIBLE);
                SetWindowPlacement(h,&previous);
                SetWindowPos(h,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
            }
        }
        if(!fullscreen && width && height) {
            const auto r=frame(width,height,GetDpiForWindow(h));
            SetWindowPos(h,nullptr,0,0,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOMOVE);
        }
    }
    static LRESULT CALLBACK procedure(HWND h,UINT m,WPARAM w,LPARAM l) {
        if(m==WM_NCCREATE)
            SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
        auto* self=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(!self) return DefWindowProcW(h,m,w,l);
        switch(m) {
        case show_game:
            ShowWindow(h,SW_SHOWNORMAL);
            self->change_mode(h,w!=0,0,0);
            SetForegroundWindow(h);
            SetFocus(h);
            return 0;
        case set_mode:
            self->change_mode(h,w!=0,LOWORD(l),HIWORD(l));
            return 0;
        case finish: DestroyWindow(h); return 0;
        case WM_CLOSE: self->close_requested=true; return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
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
    void show(const Preferences& p) const { SendMessageW(handle,show_game,p.fullscreen,0); }
    bool focused() const { return GetForegroundWindow()==handle && !IsIconic(handle); }
    void reconnect_controller() { controllers.reconnect(); }
    void apply(const Preferences& p,bool resize) {
        SendMessageW(handle,set_mode,p.fullscreen,resize?MAKELPARAM(p.width,p.height):0);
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
        result.connected=controllers.poll(device,result.pad);
        return result;
    }
#else
    SDL_Window* handle=nullptr;
    uint32_t thread_id=0;
    SDL_GameController* pad=nullptr;
    int current_device=-2;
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
        if(pad) SDL_GameControllerClose(pad);
        SDL_DestroyWindow(handle);
        SDL_QuitSubSystem(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER);
    }
    void show(const Preferences& p) {
        SDL_ShowWindow(handle);
        apply(p,false);
        SDL_RaiseWindow(handle);
    }
    bool focused() const { return SDL_GetKeyboardFocus()==handle && !(SDL_GetWindowFlags(handle)&SDL_WINDOW_MINIMIZED); }
    void reconnect_controller() { current_device=-2; }
    void apply(const Preferences& p,bool resize) {
        if(p.fullscreen!=fullscreen) {
            const bool had_focus=focused();
            if(SDL_SetWindowFullscreen(handle,p.fullscreen?SDL_WINDOW_FULLSCREEN_DESKTOP:0)!=0)
                throw std::runtime_error(SDL_GetError());
            fullscreen=p.fullscreen;
            // On X11 switching modes can unmap and remap this window.
            // Keep input on the game only for a foreground mode change.
            if(had_focus) {
                SDL_RaiseWindow(handle);
                SDL_SetWindowInputFocus(handle);
            }
        }
        if(!fullscreen && resize) SDL_SetWindowSize(handle,p.width,p.height);
    }
    Controls poll(int device) {
        Controls result;
        SDL_Event e{};
        while(SDL_PollEvent(&e)) {
            switch(e.type) {
            case SDL_QUIT: close_requested=true; break;
            case SDL_WINDOWEVENT:
                if(e.window.windowID!=SDL_GetWindowID(handle)) break;
                if(e.window.event==SDL_WINDOWEVENT_CLOSE) close_requested=true;
                if(e.window.event==SDL_WINDOWEVENT_RESIZED && !fullscreen &&
                   !(SDL_GetWindowFlags(handle)&(SDL_WINDOW_MAXIMIZED|SDL_WINDOW_MINIMIZED)))
                    new_size(e.window.data1,e.window.data2);
                break;
            case SDL_KEYDOWN:
                if(!e.key.repeat) result.keys[scooby::frontend::key_code(e.key.keysym.sym)]=true;
                break;
            case SDL_MOUSEBUTTONDOWN: if(e.button.button==SDL_BUTTON_LEFT) result.click=true; break;
            case SDL_MOUSEWHEEL: result.wheel+=float(e.wheel.y); break;
            case SDL_CONTROLLERDEVICEADDED: case SDL_CONTROLLERDEVICEREMOVED: current_device=-2; break;
            }
        }
        if(current_device!=device) {
            current_device=device;
            if(pad) { SDL_GameControllerClose(pad); pad=nullptr; }
            if(device!=0) {
                int slot=0;
                for(int i=0;i<SDL_NumJoysticks() && slot<4;++i) {
                    if(!SDL_IsGameController(i)) continue;
                    ++slot;
                    if(device>0 && device!=slot) continue;
                    pad=SDL_GameControllerOpen(i);
                    if(pad) break;
                }
            }
        }
        int count=0;
        const auto* down=SDL_GetKeyboardState(&count);
        for(int i=1;i<count;++i) if(down[i])
            result.keys[scooby::frontend::key_code(SDL_GetKeyFromScancode(SDL_Scancode(i)))]=true;
        result.keys[0]=false;
        int x=0,y=0,w=0,h=0;
        const auto pointer=SDL_GetMouseState(&x,&y);
        SDL_GetWindowSize(handle,&w,&h);
        if(w && h) {
            result.mouse_x=float(x)/w;
            result.mouse_y=float(y)/h;
        }
        result.click|=(pointer&SDL_BUTTON(SDL_BUTTON_LEFT))!=0;
        result.connected=pad && SDL_GameControllerGetAttached(pad);
        if(result.connected) result.pad=scooby::frontend::poll_pad(pad);
        return result;
    }
#endif
};
} // namespace caper
