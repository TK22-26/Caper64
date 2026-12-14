#include "scooby/enhancements.hpp"
#include <windows.h>
#include <winternl.h>
#include <d3dkmthk.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

namespace scooby::frontend {
using Microsoft::WRL::ComPtr;

// Probe the live WDDM state, not a registry preference waiting for a reboot.
// The Streamline driver check still decides whether the chosen GPU can run FG.
static FrameGeneration scheduling() {
    ComPtr<IDXGIFactory1> factory;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return FrameGeneration::unavailable;
    auto result = FrameGeneration::unavailable;
    for (UINT i = 0;; ++i) {
        ComPtr<IDXGIAdapter1> gpu;
        if (FAILED(factory->EnumAdapters1(i, &gpu))) break;
        DXGI_ADAPTER_DESC1 desc{};
        if (FAILED(gpu->GetDesc1(&desc)) || desc.VendorId != 0x10de ||
            (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) continue;
        D3DKMT_OPENADAPTERFROMLUID open{};
        open.AdapterLuid = desc.AdapterLuid;
        if (D3DKMTOpenAdapterFromLuid(&open) < 0) continue;
        D3DKMT_WDDM_2_7_CAPS caps{};
        D3DKMT_QUERYADAPTERINFO query{};
        query.Type = KMTQAITYPE_WDDM_2_7_CAPS;
        query.hAdapter = open.hAdapter;
        query.PrivateDriverDataSize = sizeof(caps);
        query.pPrivateDriverData = &caps;
        const auto status = D3DKMTQueryAdapterInfo(&query);
        D3DKMT_CLOSEADAPTER close{};
        close.hAdapter = open.hAdapter;
        D3DKMTCloseAdapter(&close);
        if (status < 0 || !caps.HwSchSupported) continue;
        if (caps.HwSchEnabled) return FrameGeneration::available;
        result = FrameGeneration::scheduling_off;
    }
    return result;
}

FrameGeneration probe_frame_generation(const std::filesystem::path& renderer_dir) noexcept try {
    const auto gpu = scheduling();
    if (gpu != FrameGeneration::available) return gpu;
    for (const wchar_t* name : {L"sl.interposer.dll", L"sl.common.dll", L"sl.dlss_g.dll",
                                L"sl.reflex.dll", L"sl.pcl.dll", L"nvngx_dlssg.dll"}) {
        std::error_code error;
        const auto path = renderer_dir / L"streamline" / name;
        if (!std::filesystem::is_regular_file(path, error) || error)
            return FrameGeneration::missing_runtime;
    }
    return FrameGeneration::available;
} catch (...) {
    return FrameGeneration::unavailable;
}
} // namespace scooby::frontend
