#pragma once
#include "display_sizes.hpp"
#ifdef _WIN32
#include <windows.h>
#else
#include <SDL.h>
#endif

namespace scooby::frontend {
#ifdef _WIN32
inline MONITORINFOEXW monitor_info(HWND window) {
    MONITORINFOEXW m{};
    m.cbSize=sizeof(m);
    GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&m);
    return m;
}
inline std::vector<int> display_sizes(HWND window) {
    std::vector<int> choices{0};
    auto monitor=monitor_info(window);
    DEVMODEW mode{};mode.dmSize=sizeof(mode);
    for(DWORD i=0;EnumDisplaySettingsW(monitor.szDevice,i,&mode);++i)
        if(mode.dmBitsPerPel==32 && !(mode.dmDisplayFlags&DM_INTERLACED))
            add_display_size(choices,int(mode.dmPelsWidth),int(mode.dmPelsHeight));
    return choices;
}
#else
inline std::vector<int> display_sizes(SDL_Window* window) {
    std::vector<int> choices{0};
    const int index=SDL_GetWindowDisplayIndex(window);
    const int count=SDL_GetNumDisplayModes(index);
    for(int i=0;i<count;++i) {
        SDL_DisplayMode mode{};
        if(SDL_GetDisplayMode(index,i,&mode)==0)
            add_display_size(choices,mode.w,mode.h);
    }
    return choices;
}
#endif
} // namespace scooby::frontend
