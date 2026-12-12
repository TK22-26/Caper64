#pragma once
// Original adapter for the supplied vector launcher artwork. Direct2D is a
// Windows system component; no browser, network or third-party SVG runtime.
#include <RmlUi_Renderer_DX11.h>
#include <d2d1_3.h>
#include <d2d1svg.h>
#include <wrl/client.h>
#include <fstream>
#include <filesystem>
#include <cstring>
#include <iterator>
#include <stdexcept>
#include <vector>

class LauncherRenderer : public RenderInterface_DX11 {
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    std::filesystem::path assets_;
public:
    LauncherRenderer(ID3D11Device* device,const std::filesystem::path& assets):RenderInterface_DX11(device),device_(device),assets_(assets){}
    Rml::TextureHandle LoadTexture(Rml::Vector2i& dimensions,const Rml::String& source) override {
        if(std::filesystem::path(source).extension()!=".svg")return RenderInterface_DX11::LoadTexture(dimensions,source);
        using Microsoft::WRL::ComPtr;
        const auto checked=[](HRESULT hr){if(FAILED(hr))throw std::runtime_error("SVG graphics operation failed");};
        try {
            auto path=std::filesystem::u8path(source);
            if(path.is_relative())path=assets_/path;
            std::ifstream file(path,std::ios::binary);
            if(!file)throw std::runtime_error("SVG file missing");
            const std::string xml((std::istreambuf_iterator<char>(file)),{});
            ComPtr<IStream> stream;checked(CreateStreamOnHGlobal(nullptr,TRUE,&stream));
            ULONG written=0;checked(stream->Write(xml.data(),ULONG(xml.size()),&written));
            LARGE_INTEGER start{};checked(stream->Seek(start,STREAM_SEEK_SET,nullptr));
            ComPtr<ID2D1Factory1> factory;checked(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,IID_PPV_ARGS(&factory)));
            ComPtr<IDXGIDevice> dxgi;checked(device_.As(&dxgi));
            ComPtr<ID2D1Device> device;checked(factory->CreateDevice(dxgi.Get(),&device));
            ComPtr<ID2D1DeviceContext> base;checked(device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,&base));
            ComPtr<ID2D1DeviceContext5> context;checked(base.As(&context));
            ComPtr<ID2D1SvgDocument> svg;checked(context->CreateSvgDocument(stream.Get(),D2D1::SizeF(1280,652),&svg));
            ComPtr<ID2D1SvgElement> root;svg->GetRoot(&root);
            D2D1_SVG_LENGTH width{1280,D2D1_SVG_LENGTH_UNITS_NUMBER},height{652,D2D1_SVG_LENGTH_UNITS_NUMBER};
            checked(root->GetAttributeValue(L"width",&width));checked(root->GetAttributeValue(L"height",&height));
            if(width.value<=0 || height.value<=0 || width.value>4096 || height.value>4096)throw std::runtime_error("Invalid SVG dimensions");
            checked(svg->SetViewportSize(D2D1::SizeF(width.value,height.value)));
            dimensions={int(width.value*2),int(height.value*2)};
            const auto size=D2D1::SizeU(UINT32(dimensions.x),UINT32(dimensions.y));
            const auto format=D2D1::PixelFormat(DXGI_FORMAT_R8G8B8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED);
            ComPtr<ID2D1Bitmap1> target,readback;
            auto properties=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,format);
            checked(context->CreateBitmap(size,nullptr,0,&properties,&target));
            properties.bitmapOptions=D2D1_BITMAP_OPTIONS_CPU_READ|D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
            checked(context->CreateBitmap(size,nullptr,0,&properties,&readback));
            context->SetTarget(target.Get());context->SetTransform(D2D1::Matrix3x2F::Scale(2,2));
            context->BeginDraw();context->Clear(D2D1::ColorF(0,0));context->DrawSvgDocument(svg.Get());checked(context->EndDraw());
            context->SetTarget(nullptr);checked(readback->CopyFromBitmap(nullptr,target.Get(),nullptr));
            std::vector<Rml::byte> pixels(size_t(dimensions.x)*dimensions.y*4);
            D2D1_MAPPED_RECT mapped{};checked(readback->Map(D2D1_MAP_OPTIONS_READ,&mapped));
            for(int y=0;y<dimensions.y;++y)memcpy(pixels.data()+size_t(y)*dimensions.x*4,mapped.bits+size_t(y)*mapped.pitch,size_t(dimensions.x)*4);
            readback->Unmap();return GenerateTexture({pixels.data(),pixels.size()},dimensions);
        }catch(const std::exception& error){
            Rml::Log::Message(Rml::Log::LT_ERROR,"Cannot load %s: %s",source.c_str(),error.what());
            // RmlUi draws a white rectangle for texture handle zero. Keep the
            // background legible if a texture could not load.
            const Rml::byte transparent[4]{};dimensions={1,1};
            return GenerateTexture({transparent,4},dimensions);
        }
    }
};
