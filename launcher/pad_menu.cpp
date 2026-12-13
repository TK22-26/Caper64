#include "pad_menu.hpp"
#include "../src/renderer/game_menu.hpp"
#ifdef _WIN32
#include "backends/imgui_impl_dx11.h"
#else
#include "backends/imgui_impl_opengl3.h"
#endif
#include <chrono>
#include <stdexcept>

namespace {
const unsigned char font_data[] = {
#include "pad_font.inc"
};
using Clock = std::chrono::steady_clock;
}

struct PadMenu::Impl {
    ImGuiContext* context = ImGui::CreateContext();
    Clock::time_point last;
    bool open = false, first = false, connected = false;
    bool toggle_held = false, cancel = false;
    std::array<bool,256> keys{};
    uint32_t buttons = 0;

    Impl() {
        ImGui::SetCurrentContext(context);
        auto& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigInputTrickleEventQueue = false;
        io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = false;
        cfg.OversampleH = cfg.OversampleV = 2;
        io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(font_data),sizeof(font_data),38.f,&cfg);
    }
    ~Impl() {
        ImGui::SetCurrentContext(context);
        if (ImGui::GetIO().BackendRendererUserData) {
#ifdef _WIN32
            ImGui_ImplDX11_Shutdown();
#else
            ImGui_ImplOpenGL3_Shutdown();
#endif
        }
        ImGui::DestroyContext(context);
    }
};

#ifdef _WIN32
PadMenu::PadMenu(ID3D11Device* device, ID3D11DeviceContext* context) : impl(std::make_unique<Impl>()) {
    if (!ImGui_ImplDX11_Init(device, context)) throw std::runtime_error("Cannot initialize controller menu");
}
#else
PadMenu::PadMenu() : impl(std::make_unique<Impl>()) {
    if (!ImGui_ImplOpenGL3_Init("#version 330 core")) throw std::runtime_error("Cannot initialize controller menu");
}
#endif
PadMenu::~PadMenu() = default;

void PadMenu::show() {
    auto& p = *impl;
    if (p.open) return;
    ImGui::SetCurrentContext(p.context);
    ImGui::GetIO().ClearEventsQueue();
    ImGui::GetIO().ClearInputKeys();
    p.open = p.first = p.toggle_held = true;
    p.cancel = false;
    p.last = Clock::now();
}
void PadMenu::hide() { impl->open = false; }
bool PadMenu::visible() const { return impl->open; }

void PadMenu::input(const std::array<bool,256>& keys, const scooby::frontend::Gamepad& pad, bool connected,
                    int mouse_x, int mouse_y, bool mouse_down, float wheel) {
    auto& p = *impl;
    if (!p.open) return;
    ImGui::SetCurrentContext(p.context);
    auto& io = ImGui::GetIO();
    p.keys = keys;
    p.connected = connected;
    p.buttons = 0;
    for (int i=0; i<22; ++i) {
        if (scooby::frontend::pad_pressed(pad,i+1)) p.buttons |= 1u << i;
    }
    // A menu chord already held when we opened must first be released.
    const bool toggle = keys[27] || keys[121] || (pad.wButtons & 0x30) == 0x30;
    p.cancel |= toggle && !p.toggle_held;
    p.toggle_held = toggle;
    io.AddMousePosEvent(float(mouse_x),float(mouse_y));
    io.AddMouseButtonEvent(0,mouse_down);
    if (wheel) io.AddMouseWheelEvent(0,wheel);
    io.AddKeyEvent(ImGuiKey_Enter,keys[13]);
    io.AddKeyEvent(ImGuiKey_Space,keys[32]);
    io.AddKeyEvent(ImGuiKey_PageUp,keys[33]);
    io.AddKeyEvent(ImGuiKey_PageDown,keys[34]);
    io.AddKeyEvent(ImGuiKey_LeftArrow,keys[37]);
    io.AddKeyEvent(ImGuiKey_UpArrow,keys[38]);
    io.AddKeyEvent(ImGuiKey_RightArrow,keys[39]);
    io.AddKeyEvent(ImGuiKey_DownArrow,keys[40]);
    io.AddKeyEvent(ImGuiKey_GamepadDpadUp,pad.wButtons & 1);
    io.AddKeyEvent(ImGuiKey_GamepadDpadDown,pad.wButtons & 2);
    io.AddKeyEvent(ImGuiKey_GamepadDpadLeft,pad.wButtons & 4);
    io.AddKeyEvent(ImGuiKey_GamepadDpadRight,pad.wButtons & 8);
    io.AddKeyEvent(ImGuiKey_GamepadL1,pad.wButtons & 0x100);
    io.AddKeyEvent(ImGuiKey_GamepadR1,pad.wButtons & 0x200);
    io.AddKeyEvent(ImGuiKey_GamepadFaceDown,pad.wButtons & 0x1000);
    io.AddKeyEvent(ImGuiKey_GamepadFaceRight,pad.wButtons & 0x2000);
    io.AddKeyEvent(ImGuiKey_GamepadLStickUp,pad.sThumbLY > 16384);
    io.AddKeyEvent(ImGuiKey_GamepadLStickDown,pad.sThumbLY < -16384);
    io.AddKeyEvent(ImGuiKey_GamepadLStickLeft,pad.sThumbLX < -16384);
    io.AddKeyEvent(ImGuiKey_GamepadLStickRight,pad.sThumbLX > 16384);
}

PadMenu::Result PadMenu::render(scooby::launcher::Preferences& prefs, int width, int height) {
    auto& p = *impl;
    if (!p.open || width <= 0 || height <= 0) return Result::none;
    ImGui::SetCurrentContext(p.context);
    auto& io = ImGui::GetIO();
    const auto now = Clock::now();
    io.DeltaTime = (std::max)(.001f,std::chrono::duration<float>(now - p.last).count());
    p.last = now;
    io.DisplaySize = ImVec2(float(width),float(height));
    io.AddKeyEvent(ImGuiKey_Escape,p.cancel);
    p.cancel = false;
#ifdef _WIN32
    ImGui_ImplDX11_NewFrame();
#else
    ImGui_ImplOpenGL3_NewFrame();
#endif
    ImGui::NewFrame();
    caper::menu::raw_input(p.keys,p.buttons,p.connected);
    auto action = caper::menu::draw(prefs,p.first,false);
    p.first = false;
    ImGui::Render();
#ifdef _WIN32
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
#else
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
#endif
    using Action = caper::menu::Action;
    if (action == Action::apply) return Result::changed;
    if (action == Action::resume || action == Action::quit) {
        hide();
        return action == Action::quit ? Result::quit : Result::resume;
    }
    return Result::none;
}
