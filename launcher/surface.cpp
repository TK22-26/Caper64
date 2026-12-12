// Transparent RmlUi surface adapted from JFG's MIT launcher presentation.
// Copyright and license terms are in third_party/jfg/LICENSE.
#include "surface.hpp"
#include <RmlUi_Platform_Win32.h>
#include <RmlUi_Renderer_DX11.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <wrl/client.h>
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include "svg_renderer.hpp"
#include "scene_motion.hpp"

using Microsoft::WRL::ComPtr;
namespace {
void check(HRESULT result) {if(FAILED(result))throw std::runtime_error("Launcher graphics error "+std::to_string(uint32_t(result)));}
std::string utf8(const std::filesystem::path& p){const auto s=p.u8string();return {s.begin(),s.end()};}
struct LogSystem : SystemInterface_Win32 {
    std::ofstream log;
    explicit LogSystem(const std::filesystem::path& file):log(file,std::ios::app){}
    bool LogMessage(Rml::Log::Type type,const Rml::String& text) override {log<<int(type)<<": "<<text<<'\n';log.flush();return true;}
};
}
struct Surface::Impl {
    HWND window;
    HWND mouse_window=nullptr;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> gpu;
    ComPtr<IDXGISwapChain1> swap;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<IDCompositionDevice> composition;
    ComPtr<IDCompositionTarget> composition_target;
    ComPtr<IDCompositionVisual> visual;
    LogSystem system;
    TextInputMethodEditor_Win32 ime;
    std::unique_ptr<RenderInterface_DX11> renderer;
    Rml::Context* context=nullptr;
    Rml::ElementDocument* document=nullptr;
    bool initialized=false;
    int width=0,height=0;
    Impl(HWND h,const std::filesystem::path& log):window(h),system(log){}
    ~Impl(){
        if(context){const auto name=context->GetName();Rml::RemoveContext(name);Rml::ReleaseRenderManagers();}
        if(initialized)Rml::Shutdown();
    }
};
Surface::Surface(HWND window,const std::filesystem::path& assets,const std::filesystem::path& log,bool panel):impl_(std::make_unique<Impl>(window,log)) {
    auto& s=*impl_;
    check(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                           nullptr,0,D3D11_SDK_VERSION,&s.device,nullptr,&s.gpu));
    ComPtr<IDXGIDevice> dxgi;check(s.device.As(&dxgi));
    ComPtr<IDXGIAdapter> adapter;check(dxgi->GetAdapter(&adapter));
    ComPtr<IDXGIFactory2> factory;check(adapter->GetParent(IID_PPV_ARGS(&factory)));
    DXGI_SWAP_CHAIN_DESC1 desc{};desc.Width=desc.Height=1;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=2;
    desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;desc.AlphaMode=DXGI_ALPHA_MODE_PREMULTIPLIED;
    check(factory->CreateSwapChainForComposition(s.device.Get(),&desc,nullptr,&s.swap));
    check(DCompositionCreateDevice(dxgi.Get(),IID_PPV_ARGS(&s.composition)));
    check(s.composition->CreateTargetForHwnd(window,TRUE,&s.composition_target));
    check(s.composition->CreateVisual(&s.visual));check(s.visual->SetContent(s.swap.Get()));
    check(s.composition_target->SetRoot(s.visual.Get()));check(s.composition->Commit());
    s.system.SetWindow(window);
    s.renderer=std::make_unique<LauncherRenderer>(s.device.Get(),assets);
    if(!panel) {
    Rml::SetSystemInterface(&s.system);Rml::SetRenderInterface(s.renderer.get());Rml::SetTextInputHandler(&s.ime);
    if(!Rml::Initialise())throw std::runtime_error("Cannot initialize RmlUi");s.initialized=true;
    wchar_t windows[32768]{};if(!GetWindowsDirectoryW(windows,32768))throw std::runtime_error("Windows font directory unavailable");
    const auto fonts=std::filesystem::path(windows)/"Fonts";
    if(!Rml::LoadFontFace(utf8(fonts/"segoeui.ttf")))throw std::runtime_error("Cannot load the local Windows UI font");
    Rml::LoadFontFace(utf8(fonts/"segoeuib.ttf"));
    if(!Rml::LoadFontFace(utf8(assets/"fonts/Creepster-Regular.ttf")) ||
       !Rml::LoadFontFace(utf8(assets/"fonts/Fredoka[wdth,wght].ttf")) ||
       !Rml::LoadFontFace(utf8(assets/"fonts/JetBrainsMono[wght].ttf")))
        throw std::runtime_error("Cannot load the bundled launcher fonts");
    }
    s.context=Rml::CreateContext(panel?"scooby-panel":"scooby-launcher",{1,1},s.renderer.get());
    if(!s.context)throw std::runtime_error("Cannot create RmlUi context");
    s.document=s.context->LoadDocument(utf8(assets/(panel?"panel.rml":"main.rml")));
    if(!s.document)throw std::runtime_error("Cannot load launcher interface");
    BOOL animate=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animate,0);
    s.document->SetClass("reduced-motion",!animate);
    s.document->Show();resize();
}
Surface::~Surface()=default;
void Surface::resize(){
    auto& s=*impl_;RECT area{};GetClientRect(s.window,&area);
    const int w=std::max(1L,area.right),h=std::max(1L,area.bottom);
    float density=GetDpiForWindow(s.window)/96.f;
    s.context->SetDensityIndependentPixelRatio(density);
    if(w==s.width && h==s.height)return;
    s.width=w;s.height=h;s.gpu->OMSetRenderTargets(0,nullptr,nullptr);s.target.Reset();
    check(s.swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0));
    ComPtr<ID3D11Texture2D> buffer;check(s.swap->GetBuffer(0,IID_PPV_ARGS(&buffer)));
    check(s.device->CreateRenderTargetView(buffer.Get(),nullptr,&s.target));
    s.context->SetDimensions({w,h});s.renderer->SetViewport(w,h);
}
void Surface::render(){
    auto& s=*impl_;
    const double scene_time=s.system.GetElapsedTime();
    scene_motion::update(s.document,scene_time);s.context->Update();const float clear[]{0,0,0,0};s.gpu->ClearRenderTargetView(s.target.Get(),clear);
    s.renderer->BeginFrame();s.context->Render();s.renderer->EndFrame(s.target.Get());
    check(s.swap->Present(1,0));
}
void Surface::message(HWND source,UINT m,WPARAM w,LPARAM l){
    auto& s=*impl_;
    // The bar and the input shield share one RmlUi context, but Windows sends
    // mouse-leave events separately for each HWND. The stock single-window
    // tracker would clear the dropdown hover as soon as the pointer enters it.
    if(m==WM_MOUSEMOVE) {
        if(s.mouse_window!=source) {
            if(s.mouse_window) {
                TRACKMOUSEEVENT cancel{sizeof(cancel),TME_LEAVE|TME_CANCEL,s.mouse_window,0};TrackMouseEvent(&cancel);
            }
            TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,source,0};
            s.mouse_window=TrackMouseEvent(&track)?source:nullptr;
        }
        s.context->ProcessMouseMove(int(short(LOWORD(l))),int(short(HIWORD(l))),RmlWin32::GetKeyModifierState());
    } else if(m==WM_MOUSELEAVE) {
        // A queued leave from the previous HWND must not erase the new hover.
        if(s.mouse_window==source){s.mouse_window=nullptr;s.context->ProcessMouseLeave();}
    } else {
        RmlWin32::WindowProcedure(s.context,s.ime,s.window,m,w,l);
    }
}
Rml::ElementDocument* Surface::document() const{return impl_->document;}
Rml::Context* Surface::context() const{return impl_->context;}
