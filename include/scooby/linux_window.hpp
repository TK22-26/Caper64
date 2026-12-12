#pragma once

#include <SDL.h>
#include <librsvg/rsvg.h>

namespace scooby::linux_window {
// Native Wayland compositors use the application ID to resolve the .desktop
// icon. X11 also uses this name for grouping launcher and game windows.
inline void set_identity() {
    SDL_setenv("SDL_VIDEO_X11_WMCLASS","Caper64",1);
    SDL_setenv("SDL_VIDEO_WAYLAND_WMCLASS","Caper64",1);
}

inline void set_icon(SDL_Window* window) {
    static constexpr char svg[] =
#include "caper64_icon.inc"
    ;
    auto* icon=rsvg_handle_new_from_data(reinterpret_cast<const guint8*>(svg),sizeof(svg)-1,nullptr);
    if(!icon)return;
    constexpr int side=128;
    auto* pixels=SDL_CreateRGBSurfaceWithFormat(0,side,side,32,SDL_PIXELFORMAT_ARGB8888);
    if(pixels){
        auto* surface=cairo_image_surface_create_for_data(static_cast<unsigned char*>(pixels->pixels),
            CAIRO_FORMAT_ARGB32,side,side,pixels->pitch);
        auto* context=cairo_create(surface);
        const RsvgRectangle viewport{0,0,side,side};
        const bool rendered=rsvg_handle_render_document(icon,context,&viewport,nullptr);
        cairo_destroy(context);
        cairo_surface_flush(surface);
        cairo_surface_destroy(surface);
        if(rendered){
            // Cairo stores premultiplied channels. SDL expects straight alpha.
            for(int y=0;y<side;++y){
                auto* row=reinterpret_cast<Uint32*>(static_cast<Uint8*>(pixels->pixels)+y*pixels->pitch);
                for(int x=0;x<side;++x){
                    const auto argb=row[x],alpha=argb>>24;
                    if(!alpha || alpha==255)continue;
                    const auto channel=[=](int shift){return ((((argb>>shift)&255)*255+alpha/2)/alpha)<<shift;};
                    row[x]=(alpha<<24)|channel(16)|channel(8)|channel(0);
                }
            }
            SDL_SetWindowIcon(window,pixels);
        }
        SDL_FreeSurface(pixels);
    }
    g_object_unref(icon);
}
} // namespace scooby::linux_window
