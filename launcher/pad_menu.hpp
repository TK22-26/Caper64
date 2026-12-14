#pragma once

#include "scooby/frontend_input.hpp"
#include "scooby/preferences.hpp"
#include <array>
#include <memory>

#ifdef _WIN32
struct ID3D11Device;
struct ID3D11DeviceContext;
#endif

// One launcher menu on the main window. Its graphics context must still be
// current when the host destroys it. The launcher retains input ownership.
class PadMenu {
public:
    enum class Result { none, changed, resume, quit };
#ifdef _WIN32
    PadMenu(ID3D11Device* device, ID3D11DeviceContext* context);
#else
    PadMenu();
#endif
    ~PadMenu();
    PadMenu(const PadMenu&) = delete;
    PadMenu& operator=(const PadMenu&) = delete;
    void show(uint32_t languages, std::vector<int> resolutions);
    void hide();
    bool visible() const;
    void input(const std::array<bool,256>& keys, const scooby::frontend::Gamepad& pad, bool connected,
               int mouse_x, int mouse_y, bool mouse_down, float wheel = 0);
    Result render(scooby::launcher::Preferences& prefs, int width, int height);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
