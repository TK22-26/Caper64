#pragma once
#include <RmlUi_Renderer_GL3.h>
#include <librsvg/rsvg.h>
#include <algorithm>
#include <memory>
#include <vector>

// Render the same SVG layers as the Direct2D frontend. Cairo's premultiplied
// ARGB pixels need a channel swap before RmlUi can use them as RGBA textures.
class SvgRenderer final : public RenderInterface_GL3 {
public:
    Rml::TextureHandle LoadTexture(Rml::Vector2i& size,const Rml::String& source) override {
        if(!source.ends_with(".svg"))return RenderInterface_GL3::LoadTexture(size,source);
        std::unique_ptr<RsvgHandle,decltype(&g_object_unref)> file(
            rsvg_handle_new_from_file(source.c_str(),nullptr),g_object_unref);
        if(!file)return missing(size,source);
        gboolean has_width=false,has_height=false;
        RsvgLength width{},height{};
        rsvg_handle_get_intrinsic_dimensions(file.get(),&has_width,&width,&has_height,&height,nullptr,nullptr);
        if(!has_width || !has_height || width.length<=0 || height.length<=0 ||
           width.length>4096 || height.length>4096)return missing(size,source);
        size={int(width.length*2),int(height.length*2)};
        std::vector<Rml::byte> pixels(size_t(size.x)*size.y*4);
        std::unique_ptr<cairo_surface_t,decltype(&cairo_surface_destroy)> surface(
            cairo_image_surface_create_for_data(pixels.data(),CAIRO_FORMAT_ARGB32,size.x,size.y,4*size.x),
            cairo_surface_destroy);
        std::unique_ptr<cairo_t,decltype(&cairo_destroy)> context(cairo_create(surface.get()),cairo_destroy);
        const RsvgRectangle view{0,0,double(size.x),double(size.y)};
        if(!rsvg_handle_render_document(file.get(),context.get(),&view,nullptr))return missing(size,source);
        cairo_surface_flush(surface.get());
        for(size_t i=0;i<pixels.size();i+=4)std::swap(pixels[i],pixels[i+2]);
        return GenerateTexture({pixels.data(),pixels.size()},size);
    }
private:
    Rml::TextureHandle missing(Rml::Vector2i& size,const Rml::String& source) {
        Rml::Log::Message(Rml::Log::LT_ERROR,"Cannot load %s",source.c_str());
        const Rml::byte clear[4]{};
        size={1,1};
        return GenerateTexture({clear,4},size);
    }
};
