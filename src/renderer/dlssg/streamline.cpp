// Streamline 2.14.16. This translation unit is the sole SDK dependency.
// The signed Windows runtime is optional, local and never fetched here.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <sl_security.h>
#include <volk.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <shared_mutex>
#include <sl_dlss_g.h>
#include <sl_reflex.h>

#include "streamline.hpp"

static_assert(SL_VERSION_MAJOR == 2 && SL_VERSION_MINOR == 14 && SL_VERSION_PATCH == 16);
static_assert(sizeof(void*) == 8);

namespace caper::dlssg {
namespace {
namespace fs = std::filesystem;
using sl::PCLMarker;
using sl::Result;
using Mode = sl::DLSSGMode;
constexpr auto ok = Result::eOk;
const sl::ViewportHandle viewport{0};
constexpr sl::Feature features[] = {sl::kFeatureDLSS_G, sl::kFeatureReflex, sl::kFeaturePCL};
constexpr const wchar_t* modules[] = {
    L"sl.interposer.dll", L"sl.common.dll", L"sl.dlss_g.dll", L"sl.reflex.dll",
    L"sl.pcl.dll", L"nvngx_dlssg.dll"
};
// A stable NGX custom-engine project identity, shared by both cartridge revisions.
constexpr char project[] = "9e545906-0d2f-53d0-aa40-14c09d4b2ec1";

struct Api {
    PFN_vkGetInstanceProcAddr gipa{};
    PFun_slInit* init{};
    PFun_slShutdown* stop{};
    PFun_slIsFeatureSupported* supports{};
    PFun_slIsFeatureLoaded* loaded{};
    PFun_slGetFeatureRequirements* requirements{};
    PFun_slGetFeatureFunction* lookup{};
    PFun_slGetNewFrameToken* token{};
    PFun_slSetConstants* constants{};
    PFun_slSetTagForFrame* tag{};
    PFun_slFreeResources* freeResources{};
    PFun_slDLSSGGetState* state{};
    PFun_slDLSSGSetOptions* options{};
    PFun_slReflexSetOptions* reflex{};
    PFun_slReflexGetState* latency{};
    PFun_slReflexSleep* sleep{};
    PFun_slPCLSetMarker* marker{};
    PFun_slPCLGetState* pcl{};
    PFun_slPCLSetOptions* configurePcl{};

    bool bind(HMODULE module) {
        auto proc = [module](auto& function, const char* name) {
            function = reinterpret_cast<std::decay_t<decltype(function)>>(GetProcAddress(module, name));
            return function != nullptr;
        };
        return proc(gipa, "vkGetInstanceProcAddr") && proc(init, "slInit") &&
            proc(stop, "slShutdown") && proc(supports, "slIsFeatureSupported") &&
            proc(loaded, "slIsFeatureLoaded") && proc(requirements, "slGetFeatureRequirements") &&
            proc(lookup, "slGetFeatureFunction") && proc(token, "slGetNewFrameToken") &&
            proc(constants, "slSetConstants") && proc(tag, "slSetTagForFrame") &&
            proc(freeResources, "slFreeResources");
    }

    // Resolve plugin methods after the proxy has created the Vulkan device.
    // Streamline's inline wrappers cache functions across renderer restarts.
    bool plugins() {
        auto bind = [this](auto& function, sl::Feature feature, const char* name) {
            void* address{};
            if (lookup(feature, name, address) != ok || !address) return false;
            function = reinterpret_cast<std::decay_t<decltype(function)>>(address);
            return true;
        };
        return bind(state, sl::kFeatureDLSS_G, "slDLSSGGetState") &&
            bind(options, sl::kFeatureDLSS_G, "slDLSSGSetOptions") &&
            bind(reflex, sl::kFeatureReflex, "slReflexSetOptions") &&
            bind(latency, sl::kFeatureReflex, "slReflexGetState") &&
            bind(sleep, sl::kFeatureReflex, "slReflexSleep") &&
            bind(marker, sl::kFeaturePCL, "slPCLSetMarker") &&
            bind(pcl, sl::kFeaturePCL, "slPCLGetState") &&
            bind(configurePcl, sl::kFeaturePCL, "slPCLSetOptions");
    }
};

// The SDK recycles FrameToken objects after MAX_FRAMES_IN_FLIGHT. Save the
// sequence separately and reject a recycled or unmatched token.
struct Frame {
    sl::FrameToken* token{};
    uint32_t serial{};
    uint64_t workload{};
    bool submitting{};
    uint32_t displayList{};
    explicit operator bool() const { return token && uint32_t(*token) == serial; }
};

struct Runtime {
    Api api;
    HMODULE library{};
    std::array<HANDLE, std::size(modules)> files{};
    bool initialized{}, attached{}, paused{}, desired{}, initialRequest{};
    bool capable{}, usable{}, enabled{}, reset{true}, prepared{}, acquired{};
    bool presentingNow{}, pendingOff{}, queueDrain{}, retained{};
    uint64_t epoch{};
    uint64_t validReports{}, multiFrameReports{};
    std::chrono::steady_clock::time_point sampleStart{};
    uint32_t sampleFrames{}, sampleOutputs{};
    bool sampleLogged{};
    Status beforeToggle = Status::Off;
    Status status = Status::Off;
    uint32_t graphicsQueues{}, computeQueues{}, pingMessage{}, minDimension{};
    VkDevice device{};
    PFN_vkWaitSemaphores wait{};
    VkSwapchainKHR chain{};
    VkFormat format{};
    uint32_t buffers{}, width{}, height{};
    VkCommandBuffer finalCommands{};
    VkSemaphore completion{};
    uint64_t completionValue{};
    Frame sim, presenting, lastTag;
    std::array<Frame, sl::MAX_FRAMES_IN_FLIGHT> frames{};
    uint64_t previous{};

    bool running() const { return capable && usable && desired && !paused; }
    Frame* find(uint64_t id) {
        for (auto& frame : frames)
            if (id && frame.workload == id && frame) return &frame;
        return nullptr;
    }
};

Runtime rt;
std::mutex mutex;
// Sleeping before simulation must not hold up the GPU and presentation threads.
std::shared_mutex lifetime;
std::atomic<int> asyncError{};

void api_error(const sl::APIError& error) {
    if (error.vkRes < VK_SUCCESS) asyncError.store(int(error.vkRes), std::memory_order_release);
}

Status failure(Result result) {
    switch (result) {
    case Result::eErrorOSDisabledHWS: return Status::HardwareSchedulingOff;
    case Result::eErrorDriverOutOfDate:
    case Result::eErrorOSOutOfDate: return Status::UnsupportedDriver;
    case Result::eErrorAdapterNotSupported:
    case Result::eErrorNoSupportedAdapterFound:
    case Result::eErrorFeatureNotSupported:
    case Result::eErrorMissingOrInvalidAPI: return Status::UnsupportedDevice;
    case Result::eErrorNoPlugins:
    case Result::eErrorFeatureFailedToLoad:
    case Result::eErrorFeatureMissing:
    case Result::eErrorFeatureMissingDependency: return Status::MissingRuntime;
    default: return Status::RuntimeError;
    }
}

void release_library() {
    if (rt.library) FreeLibrary(rt.library);
    rt.library = nullptr;
    for (auto& file : rt.files) {
        if (file && file != INVALID_HANDLE_VALUE) CloseHandle(file);
        file = nullptr;
    }
    rt.api = {};
}

// Check the Authenticode publisher of every local component using only
// cached certificates. For the interposer, check NVIDIA's second key too.
struct Trust {
    HMODULE trust = LoadLibraryExW(L"wintrust.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    HMODULE crypto = LoadLibraryExW(L"crypt32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    ~Trust() {
        if (crypto) FreeLibrary(crypto);
        if (trust) FreeLibrary(trust);
    }

    bool verify(const wchar_t* path, HANDLE file, bool interposer) const {
        if (!trust || !crypto) return false;
        auto check = reinterpret_cast<decltype(&WinVerifyTrust)>(GetProcAddress(trust, "WinVerifyTrust"));
        auto data = reinterpret_cast<decltype(&WTHelperProvDataFromStateData)>(
            GetProcAddress(trust, "WTHelperProvDataFromStateData"));
        auto signer = reinterpret_cast<decltype(&WTHelperGetProvSignerFromChain)>(
            GetProcAddress(trust, "WTHelperGetProvSignerFromChain"));
        auto name = reinterpret_cast<decltype(&CertGetNameStringW)>(GetProcAddress(crypto, "CertGetNameStringW"));
        if (!check || !data || !signer || !name) return false;

        WINTRUST_FILE_INFO info{sizeof(info), path, file, nullptr};
        CERT_STRONG_SIGN_PARA strong{};
        strong.cbSize = sizeof(strong);
        strong.dwInfoChoice = CERT_STRONG_SIGN_OID_INFO_CHOICE;
        strong.pszOID = const_cast<LPSTR>(szOID_CERT_STRONG_SIGN_OS_CURRENT);
        WINTRUST_SIGNATURE_SETTINGS signatures{};
        signatures.cbStruct = sizeof(signatures);
        signatures.dwFlags = WSS_VERIFY_SPECIFIC | WSS_GET_SECONDARY_SIG_COUNT;
        signatures.pCryptoPolicy = &strong;
        WINTRUST_DATA policy{};
        policy.cbStruct = sizeof(policy);
        policy.dwUIChoice = WTD_UI_NONE;
        policy.fdwRevocationChecks = WTD_REVOKE_NONE;
        policy.dwProvFlags = WTD_CACHE_ONLY_URL_RETRIEVAL;
        policy.dwUnionChoice = WTD_CHOICE_FILE;
        policy.pFile = &info;
        policy.pSignatureSettings = &signatures;
        policy.dwStateAction = WTD_STATEACTION_VERIFY;
        GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
        const auto valid = check(nullptr, &action, &policy) == ERROR_SUCCESS;
        auto* chain = valid ? data(policy.hWVTStateData) : nullptr;
        auto* publisher = chain ? signer(chain, 0, FALSE, 0) : nullptr;
        wchar_t organization[128]{};
        bool nvidia = publisher && publisher->csCertChain && publisher->pasCertChain &&
            name(publisher->pasCertChain[0].pCert, CERT_NAME_ATTR_TYPE, 0,
                 const_cast<LPSTR>(szOID_ORGANIZATION_NAME), organization, DWORD(std::size(organization))) > 1 &&
            _wcsicmp(organization, L"NVIDIA Corporation") == 0;
        policy.dwStateAction = WTD_STATEACTION_CLOSE;
        check(nullptr, &action, &policy);
        return nvidia && (!interposer ||
            (signatures.cSecondarySigs == 1 && sl::security::isSignedByNVIDIA(path)));
    }
};

// Do not accept an already loaded copy with the same name from a different
// installation. Recheck after SDK negotiation in case of driver overrides.
bool local_modules() {
    for (size_t i = 0; i < rt.files.size(); ++i) {
        auto module = GetModuleHandleW(modules[i]);
        if (!module) continue;
        std::array<wchar_t, 32768> path{};
        auto n = GetModuleFileNameW(module, path.data(), DWORD(path.size()));
        if (!n || n == path.size()) return false;
        auto file = CreateFileW(path.data(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ, nullptr,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return false;
        FILE_ID_INFO expected{}, loaded{};
        const bool matches = GetFileInformationByHandleEx(rt.files[i], FileIdInfo, &expected, sizeof(expected)) &&
            GetFileInformationByHandleEx(file, FileIdInfo, &loaded, sizeof(loaded)) &&
            loaded.VolumeSerialNumber == expected.VolumeSerialNumber &&
            std::memcmp(&loaded.FileId, &expected.FileId, sizeof(loaded.FileId)) == 0;
        CloseHandle(file);
        if (!matches) return false;
    }
    return true;
}

Status load_library(fs::path& directory) {
    HMODULE renderer{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&rt), &renderer))
        return Status::RuntimeError;
    std::array<wchar_t, 32768> path{};
    auto size = GetModuleFileNameW(renderer, path.data(), DWORD(path.size()));
    if (!size || size == path.size()) return Status::RuntimeError;
    directory = fs::path(path.data()).parent_path() / L"streamline";
    auto attr = GetFileAttributesW(directory.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) return Status::MissingRuntime;
    if (!directory.is_absolute() || (attr & FILE_ATTRIBUTE_REPARSE_POINT)) return Status::UntrustedRuntime;

    // The SDK enumerates candidate DLLs in its plugin directory. Admit only
    // the six production components and pin them against replacement.
    for (const auto& item : fs::directory_iterator(directory)) {
        if (_wcsicmp(item.path().extension().c_str(), L".dll") != 0) continue;
        const auto name = item.path().filename();
        if (std::none_of(std::begin(modules), std::end(modules),
            [&](const wchar_t* allowed) { return _wcsicmp(name.c_str(), allowed) == 0; }))
            return Status::UntrustedRuntime;
    }
    Trust trust;
    for (size_t i = 0; i < rt.files.size(); ++i) {
        auto file = directory / modules[i];
        attr = GetFileAttributesW(file.c_str());
        if (attr == INVALID_FILE_ATTRIBUTES) return Status::MissingRuntime;
        if (attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) return Status::UntrustedRuntime;
        rt.files[i] = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (rt.files[i] == INVALID_HANDLE_VALUE || !trust.verify(file.c_str(), rt.files[i], i == 0))
            return Status::UntrustedRuntime;
    }
    if (!local_modules()) return Status::UntrustedRuntime;
    auto dll = directory / modules[0];
    rt.library = LoadLibraryExW(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR);
    if (!rt.library || !rt.api.bind(rt.library)) return Status::MissingRuntime;
    return Status::Initializing;
}

Status initialize(const wchar_t* directory) {
    sl::Preferences pref{};
    pref.renderAPI = sl::RenderAPI::eVulkan;
    pref.engine = sl::EngineType::eCustom;
    pref.projectId = project;
    pref.engineVersion = CAPER_VERSION;
    pref.pathsToPlugins = &directory;
    pref.numPathsToPlugins = 1;
    pref.featuresToLoad = features;
    pref.numFeaturesToLoad = uint32_t(std::size(features));
    // Request neither optional OTA updates nor downloaded plugins. The NVIDIA
    // driver can still enforce its own critical updates outside these flags.
    pref.flags = sl::PreferenceFlags::eUseFrameBasedResourceTagging |
                 sl::PreferenceFlags::eDisableCLStateTracking | sl::PreferenceFlags::eDisableDebugText;
    pref.logLevel = sl::LogLevel::eOff;
    auto result = rt.api.init(pref, sl::kSDKVersion);
    if (result != ok) return failure(result);
    rt.initialized = true;
    if (!local_modules()) return Status::UntrustedRuntime;
    for (auto feature : features) {
        result = rt.api.supports(feature, sl::AdapterInfo{});
        if (result != ok) return failure(result);
        sl::FeatureRequirements requirements{};
        result = rt.api.requirements(feature, requirements);
        if (result != ok) return failure(result);
        if (!(requirements.flags & sl::FeatureRequirementFlags::eVulkanSupported))
            return Status::UnsupportedDevice;
        rt.graphicsQueues += requirements.vkNumGraphicsQueuesRequired;
        rt.computeQueues += requirements.vkNumComputeQueuesRequired;
    }
    return Status::Initializing;
}

bool markers(const Frame& frame, PCLMarker marker) {
    return frame && rt.api.marker(marker, *frame.token) == ok;
}

bool finish_render(Frame& frame) {
    if (!frame.submitting) return true;
    frame.submitting = false;
    return markers(frame, PCLMarker::eRenderSubmitEnd);
}

bool tag(const Frame& frame, VkCommandBuffer buffer, const Inputs* input) {
    if (!frame) return false;
    // Whole resource extents. Never assume an absent optional buffer is valid.
    const Image* images[] = {input ? &input->depth : nullptr, input ? &input->motion : nullptr,
        input ? &input->hudless : nullptr, input ? &input->ui : nullptr};
    sl::Resource resources[4]{};
    sl::ResourceTag tags[5]{};
    const sl::BufferType kinds[] = {sl::kBufferTypeDepth, sl::kBufferTypeMotionVectors,
        sl::kBufferTypeHUDLessColor, sl::kBufferTypeUIColorAndAlpha, sl::kBufferTypeUIAlpha};
    for (size_t n = 0; n < std::size(tags); ++n) {
        const auto* image = images[std::min<size_t>(n, 3)];
        bool supplied = image && image->image;
        if (supplied && n >= 3) supplied = (image->format == VK_FORMAT_R8_UNORM) == (n == 4);
        sl::Resource* resource = nullptr;
        if (supplied) {
            resource = &resources[std::min<size_t>(n, 3)];
            resource->type = sl::ResourceType::eTex2d;
            resource->native = image->image;
            resource->memory = image->memory;
            resource->view = image->view;
            resource->state = uint32_t(image->layout);
            resource->width = image->width;
            resource->height = image->height;
            resource->mipLevels = resource->arrayLayers = 1;
            resource->nativeFormat = uint32_t(image->format);
            resource->flags = 0;
            resource->usage = image->usage;
        }
        tags[n] = sl::ResourceTag(resource, kinds[n], sl::ResourceLifecycle::eValidUntilPresent);
    }
    return rt.api.tag(*frame.token, viewport, tags, uint32_t(std::size(tags)), buffer) == ok;
}

sl::DLSSGOptions options(const Inputs* input) {
    sl::DLSSGOptions opt{};
    opt.mode = input ? Mode::eOn : Mode::eOff;
    // A retrace can have no matching game frame. Skip generation for that
    // present without reallocating the driver's buffers on the next one.
    opt.flags = sl::DLSSGFlags::eRetainResourcesWhenOff;
    opt.numFramesToGenerate = 1;
    opt.queueParallelismMode = sl::DLSSGQueueParallelismMode::eBlockPresentingClientQueue;
    opt.onErrorCallback = api_error;
    if (input) {
        opt.numBackBuffers = rt.buffers;
        opt.colorWidth = rt.width;
        opt.colorHeight = rt.height;
        opt.colorBufferFormat = uint32_t(rt.format);
        opt.mvecDepthWidth = input->depth.width;
        opt.mvecDepthHeight = input->depth.height;
        opt.depthBufferFormat = uint32_t(input->depth.format);
        opt.mvecBufferFormat = uint32_t(input->motion.format);
        opt.hudLessBufferFormat = uint32_t(input->hudless.format);
        opt.uiBufferFormat = uint32_t(input->ui.format);
    }
    return opt;
}

// The timeline semaphore is owned by the plugin. Consume it before the
// plugin can destroy its resources (including during an off/resize cycle).
// A timed-out wait tells the capture owner to drain the presenting queue.
bool drain_inputs() {
    auto semaphore = rt.completion;
    auto value = rt.completionValue;
    rt.completion = VK_NULL_HANDLE;
    rt.completionValue = 0;
    if (semaphore && value) {
        VkSemaphoreWaitInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
        info.semaphoreCount = 1;
        info.pSemaphores = &semaphore;
        info.pValues = &value;
        if (!rt.wait || rt.wait(rt.device, &info, 1000000000ULL) != VK_SUCCESS)
            rt.queueDrain = true;
    }
    return !rt.queueDrain;
}

void deactivate() {
    if (rt.presentingNow) {
        rt.pendingOff = true;
        return;
    }
    rt.pendingOff = false;
    if (rt.enabled) drain_inputs();
    if (rt.lastTag) tag(rt.lastTag, nullptr, nullptr);
    const bool disabled = !rt.enabled || rt.api.options(viewport, options(nullptr)) == ok;
    // A user switching to another refresh mode can do so from a paused
    // menu, after the last frame already switched the feature off. Only
    // free retained memory once that present and its input fence are done.
    if (!disabled) {
        // Leave cleanup to slShutdown if the feature could still be active.
        rt.retained = false;
        rt.capable = false;
        rt.status = Status::RuntimeError;
    } else if (rt.retained && !rt.desired && !rt.queueDrain) {
        rt.retained = false;
        if (rt.api.freeResources(sl::kFeatureDLSS_G, viewport) != ok)
            std::fprintf(stderr, "DLSS Frame Generation resource release failed\n");
    }
    rt.lastTag = {};
    rt.enabled = rt.prepared = false;
    rt.sampleStart = {};
    rt.sampleFrames = rt.sampleOutputs = 0;
    rt.reset = true;
    rt.finalCommands = VK_NULL_HANDLE;
    rt.previous = 0;
}

void fail(Status reason) {
    deactivate();
    rt.capable = false;
    rt.status = reason;
}

void stop() {
    if (!rt.initialized) return;
    rt.desired = false;
    deactivate();
    if (rt.api.reflex) rt.api.reflex(sl::ReflexOptions{});
    rt.api.stop();
    if (rt.initialRequest) {
        std::fprintf(stderr, "DLSS Frame Generation driver reports with extra frames: %llu of %llu\n",
                     static_cast<unsigned long long>(rt.multiFrameReports),
                     static_cast<unsigned long long>(rt.validReports));
    }
    rt.initialized = rt.capable = rt.usable = false;
    rt.sim = rt.presenting = {};
    rt.frames = {};
    rt.completion = VK_NULL_HANDLE;
}

bool valid(const Inputs& input) {
    auto readable = [](const Image& item) {
        return item.image && item.memory && item.view && item.width && item.height &&
            (item.usage & VK_IMAGE_USAGE_SAMPLED_BIT) &&
            (item.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ||
             item.layout == VK_IMAGE_LAYOUT_GENERAL || item.layout == VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL);
    };
    auto color = [](VkFormat f) {
        return f == VK_FORMAT_B8G8R8A8_UNORM || f == VK_FORMAT_R8G8B8A8_UNORM ||
               f == VK_FORMAT_B8G8R8A8_SRGB || f == VK_FORMAT_R8G8B8A8_SRGB;
    };
    auto atDisplay = [&](const Image& image) {
        return readable(image) && image.width == rt.width && image.height == rt.height;
    };
    if (!atDisplay(input.depth) || input.depth.format != VK_FORMAT_R32_SFLOAT ||
        !atDisplay(input.motion) || input.motion.format != VK_FORMAT_R16G16_SFLOAT ||
        input.depth.image == input.motion.image) return false;
    if (input.hudless.image && (!atDisplay(input.hudless) || !color(input.hudless.format))) return false;
    if (input.ui.image && (!atDisplay(input.ui) ||
        (input.ui.format != VK_FORMAT_R8_UNORM && !color(input.ui.format)))) return false;
    auto finite = [](const auto& array) {
        return std::all_of(std::begin(array), std::end(array), [](float f) { return std::isfinite(f); });
    };
    auto orientation = [&](const float (&axis)[3]) {
        const float norm = axis[0]*axis[0] + axis[1]*axis[1] + axis[2]*axis[2];
        return finite(axis) && norm > 0.8f && norm < 1.2f;
    };
    auto matrix = [&](const float (&value)[16]) {
        return finite(value) && std::any_of(std::begin(value), std::end(value), [](float f) { return f != 0; });
    };
    const auto& c = input.camera;
    return matrix(c.cameraToClip) && matrix(c.clipToCamera) &&
        matrix(c.clipToPrevClip) && matrix(c.prevClipToClip) &&
        finite(c.position) && orientation(c.up) && orientation(c.forward) && orientation(c.right) &&
        c.nearZ > 0 && c.farZ > c.nearZ && std::isfinite(c.farZ) &&
        c.fovY > 0 && c.fovY < 3.141593f && c.aspect > 0 && std::isfinite(c.aspect);
}

sl::Constants constants(const Inputs& input) {
    const auto& camera = input.camera;
    auto matrix = [](const float* m) {
        sl::float4x4 result;
        for (unsigned i = 0; i < 4; ++i, m += 4)
            result[i] = {m[0], m[1], m[2], m[3]};
        return result;
    };
    auto vector = [](const float* v) { return sl::float3(v[0], v[1], v[2]); };
    sl::Constants c{};
    c.cameraViewToClip = matrix(camera.cameraToClip);
    c.clipToCameraView = matrix(camera.clipToCamera);
    c.clipToPrevClip = matrix(camera.clipToPrevClip);
    c.prevClipToClip = matrix(camera.prevClipToClip);
    c.cameraPos = vector(camera.position);
    c.cameraUp = vector(camera.up);
    c.cameraRight = vector(camera.right);
    c.cameraFwd = vector(camera.forward);
    c.cameraNear = camera.nearZ;
    c.cameraFar = camera.farZ;
    c.cameraFOV = camera.fovY;
    c.cameraAspectRatio = camera.aspect;
    c.jitterOffset = {0, 0};
    c.cameraPinholeOffset = {0, 0};
    c.mvecScale = {1.0f / input.motion.width, 1.0f / input.motion.height};
    c.depthInverted = camera.inverted ? sl::eTrue : sl::eFalse;
    c.cameraMotionIncluded = sl::eTrue;
    c.motionVectors3D = sl::eFalse;
    c.reset = rt.reset || input.reset || rt.presenting.workload != rt.previous + 1 ? sl::eTrue : sl::eFalse;
    return c;
}

void discard() {
    deactivate();
    if (rt.running()) rt.status = Status::WaitingForInputs;
}

bool eligible() {
    return rt.running() && rt.acquired && rt.chain && rt.presenting && rt.presenting.submitting;
}

void drop_simulation() {
    if (rt.sim) markers(rt.sim, PCLMarker::eSimulationEnd);
    rt.sim = {};
}

void cancel_frames() {
    ++rt.epoch;
    drop_simulation();
    finish_render(rt.presenting);
    rt.presenting = {};
    for (auto& frame : rt.frames) finish_render(frame);
    rt.frames = {};
}

void observe() {
    // This query must happen on the presenting thread, after the intercepted
    // present, before the host releases or reuses any input on another queue.
    sl::DLSSGState state{};
    if (rt.api.state(viewport, state, nullptr) != ok) {
        // The present was submitted but its completion fence is unknown.
        rt.queueDrain = true;
        return fail(Status::RuntimeError);
    }
    rt.completion = reinterpret_cast<VkSemaphore>(state.inputsProcessingCompletionFence);
    rt.completionValue = state.lastPresentInputsProcessingCompletionFenceValue;
    if (state.minWidthOrHeight) rt.minDimension = state.minWidthOrHeight;
    if (state.status == sl::DLSSGStatus::eFailResolutionTooLow ||
        std::min(rt.width, rt.height) < rt.minDimension) {
        rt.usable = false;
        deactivate();
        rt.status = Status::UnsupportedDisplay;
    } else if (state.status != sl::DLSSGStatus::eOk) {
        fail(Status::RuntimeError);
    } else if (!rt.pendingOff && rt.running()) {
        ++rt.validReports;
        rt.status = state.numFramesActuallyPresented > 1 ? Status::Active : Status::Ready;
        // Log one confirmation from the driver. A successful setup, a fast
        // refresh rate or a request to generate frames proves nothing on its own.
        if (rt.status == Status::Active && ++rt.multiFrameReports == 1)
            std::fprintf(stderr, "DLSS Frame Generation confirmed by the driver (%u frames presented)\n",
                         unsigned(state.numFramesActuallyPresented));
        // Time a continuous run, excluding the initial present and any
        // intervening menus. Never infer output FPS from a target rate.
        if (!rt.sampleLogged) {
            using Clock = std::chrono::steady_clock;
            if (rt.sampleStart == Clock::time_point{}) {
                if (rt.status == Status::Active) rt.sampleStart = Clock::now();
            } else {
                rt.sampleOutputs += state.numFramesActuallyPresented;
                if (++rt.sampleFrames == 120) {
                    const double seconds = std::chrono::duration<double>(Clock::now() - rt.sampleStart).count();
                    if (seconds > 0)
                        std::fprintf(stderr, "DLSS Frame Generation over 120 game frames: %.2f rendered FPS, %.2f driver-reported FPS\n",
                                     rt.sampleFrames / seconds, rt.sampleOutputs / seconds);
                    rt.sampleLogged = true;
                }
            }
        }
    }
}
} // namespace

void configure(bool enabled) noexcept {
    std::lock_guard lock(mutex);
    if (rt.library || rt.attached) return;
    rt.desired = rt.initialRequest = enabled;
    rt.status = enabled ? Status::Initializing : Status::Off;
}

void request(bool enabled) noexcept {
    std::lock_guard lock(mutex);
    if (enabled == rt.desired) return;
    rt.desired = enabled;
    if (!enabled) {
        cancel_frames();
        deactivate();
    }
    if (enabled != rt.initialRequest) {
        rt.beforeToggle = rt.status;
        rt.status = Status::RestartRequired;
    } else if (!enabled) rt.status = Status::Off;
    else if (!rt.capable) rt.status = rt.beforeToggle;
    else if (!rt.usable) rt.status = Status::UnsupportedDisplay;
    else rt.status = rt.paused ? Status::Paused : Status::Ready;
}

void suspend(bool paused) noexcept {
    std::lock_guard lock(mutex);
    if (paused == rt.paused) return;
    rt.paused = paused;
    if (paused) {
        cancel_frames();
        deactivate();
    }
    if (rt.capable && rt.desired && rt.usable) rt.status = paused ? Status::Paused : Status::Ready;
}

bool requested() noexcept {
    std::lock_guard lock(mutex);
    return rt.desired;
}

bool supported() noexcept {
    std::lock_guard lock(mutex);
    return rt.capable;
}

bool restart_required() noexcept {
    std::lock_guard lock(mutex);
    return rt.desired != rt.initialRequest;
}

Status status() noexcept {
    std::lock_guard lock(mutex);
    return rt.status;
}

const char* reason() noexcept {
    switch (status()) {
    case Status::Off: return "Off";
    case Status::Initializing: return "Starting NVIDIA DLSS Frame Generation";
    case Status::RestartRequired: return "Restart the renderer to change the Vulkan loader";
    case Status::MissingRuntime: return "Missing or incompatible Streamline runtime";
    case Status::UntrustedRuntime: return "Could not verify the NVIDIA runtime";
    case Status::HardwareSchedulingOff: return "Hardware-accelerated GPU scheduling is off";
    case Status::UnsupportedDriver: return "Windows or the graphics driver does not meet NVIDIA requirements";
    case Status::UnsupportedDevice: return "The selected GPU does not support Vulkan DLSS Frame Generation";
    case Status::UnsupportedDisplay: return "The display mode or resolution does not support frame generation";
    case Status::Ready: return "Ready";
    case Status::Paused: return "Paused";
    case Status::WaitingForInputs: return "Waiting for matching gameplay frames";
    case Status::Active: return "Generating frames";
    case Status::RuntimeError: return "Streamline reported an error";
    default: return "Unavailable";
    }
}

void shutdown() noexcept {
    std::unique_lock exclusive(lifetime);
    std::lock_guard lock(mutex);
    stop();
    release_library();
    rt = {};
    asyncError = 0;
}

void simulation_begin() noexcept {
    std::shared_lock alive(lifetime);
    std::unique_lock lock(mutex);
    if (!rt.running()) return;
    drop_simulation();
    sl::FrameToken* token{};
    if (rt.api.token(token, nullptr) != ok || !token) return fail(Status::RuntimeError);
    Frame frame{token, uint32_t(*token)};
    const auto epoch = rt.epoch;
    lock.unlock();
    const auto result = rt.api.sleep(*token);
    lock.lock();
    if (epoch != rt.epoch || !rt.running()) return;
    if (result != ok || !markers(frame, PCLMarker::eSimulationStart) ||
        !markers(frame, PCLMarker::eControllerInputSample)) return fail(Status::RuntimeError);
    rt.sim = frame;
}

namespace {
void record(uint32_t address, uint64_t id) {
    if (!rt.sim) return;
    if (!rt.running() || (!id && !address) || rt.find(id)) return drop_simulation();
    if (!markers(rt.sim, PCLMarker::eSimulationEnd)) return fail(Status::RuntimeError);
    for (auto& queued : rt.frames)
        if (address && queued.displayList == address) queued = {};
    auto& slot = rt.frames[rt.sim.serial % rt.frames.size()];
    finish_render(slot);
    slot = rt.sim;
    slot.displayList = address;
    slot.workload = id;
    rt.sim = {};
}
}

void simulation_record(uint32_t displayList) noexcept {
    std::lock_guard lock(mutex);
    record(displayList & 0x00FFFFFFu, 0);
}

void simulation_submit(uint64_t id, uint32_t displayList) noexcept {
    std::lock_guard lock(mutex);
    displayList &= 0x00FFFFFFu;
    if (!displayList) return record(0, id);
    if (!rt.running() || !id || rt.find(id)) return;
    for (auto& frame : rt.frames) {
        if (frame.displayList == displayList && frame) {
            frame.workload = id;
            frame.displayList = 0;
            return;
        }
    }
}

void cancel_simulation() noexcept {
    std::lock_guard lock(mutex);
    drop_simulation();
}

bool latency_message(uint32_t message) noexcept {
    std::lock_guard lock(mutex);
    if (!rt.capable || !message || message != rt.pingMessage) return false;
    if (rt.sim) markers(rt.sim, PCLMarker::ePCLatencyPing);
    else if (rt.presenting) markers(rt.presenting, PCLMarker::ePCLatencyPing);
    return true;
}

void render_begin(uint64_t id) noexcept {
    std::lock_guard lock(mutex);
    if (!rt.running()) return;
    auto* frame = rt.find(id);
    if (!frame || frame->submitting) return;
    if (!markers(*frame, PCLMarker::eRenderSubmitStart)) return fail(Status::RuntimeError);
    frame->submitting = true;
}

void present_workload(uint64_t id) noexcept {
    std::lock_guard lock(mutex);
    if (!rt.running() || !rt.acquired) return;
    finish_render(rt.presenting);
    rt.presenting = {};
    if (auto* frame = rt.find(id)) {
        rt.presenting = *frame;
        *frame = {};
    }
}

bool wants_inputs() noexcept {
    std::lock_guard lock(mutex);
    return eligible();
}

bool already_presented(uint64_t id) noexcept {
    std::lock_guard lock(mutex);
    return rt.running() && rt.enabled && !rt.reset && rt.previous == id;
}

void skip() noexcept {
    std::lock_guard lock(mutex);
    discard();
}

bool prepare(VkCommandBuffer commands, const Inputs& inputs) noexcept {
    std::lock_guard lock(mutex);
    if (!eligible() || !commands || !valid(inputs) || rt.prepared) {
        discard();
        return false;
    }
    if (!rt.enabled) {
        // The driver counts presents since the previous state query. Drain
        // any intervening menu or untagged frames before counting this run.
        sl::DLSSGState baseline{};
        if (rt.api.state(viewport, baseline, nullptr) != ok ||
            rt.api.options(viewport, options(&inputs)) != ok) {
            fail(Status::RuntimeError);
            return false;
        }
        rt.retained = true;
        rt.enabled = true;
    }
    rt.lastTag = rt.presenting;
    if (rt.api.constants(constants(inputs), *rt.presenting.token, viewport) != ok ||
        !tag(rt.presenting, commands, &inputs)) {
        fail(Status::RuntimeError);
        return false;
    }
    rt.prepared = true;
    rt.finalCommands = commands;
    return true;
}

bool wait_for_inputs(VkDevice device) noexcept {
    std::lock_guard lock(mutex);
    if (rt.completion && device != rt.device) return false;
    if (drain_inputs()) return true;
    fail(Status::RuntimeError);
    rt.queueDrain = false;
    return false;
}

namespace plume {
PFN_vkGetInstanceProcAddr loader() noexcept {
    std::lock_guard lock(mutex);
    rt.attached = true;
    if (!rt.initialRequest) return nullptr;
    // A proxy instance and device enable the requested extensions, features
    // and queues and perform slSetVulkanInfo internally. Native Vulkan stays
    // completely untouched when validation or preflight fails.
    try {
        fs::path directory;
        rt.status = load_library(directory);
        if (rt.status == Status::Initializing) rt.status = initialize(directory.c_str());
        if (rt.status == Status::Initializing) return rt.api.gipa;
    } catch (...) {
        rt.status = Status::RuntimeError;
    }
    stop();
    release_library();
    return nullptr;
}

bool interposed() noexcept {
    std::lock_guard lock(mutex);
    return rt.library != nullptr;
}

bool adapter(VkPhysicalDevice physical, const VkPhysicalDeviceProperties2& info) noexcept {
    std::lock_guard lock(mutex);
    if (!rt.initialized) return true;
    const auto* id = static_cast<const VkPhysicalDeviceIDProperties*>(info.pNext);
    if (info.properties.vendorID != 0x10DE || info.properties.apiVersion < VK_API_VERSION_1_3 ||
        !id || id->sType != VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES || !id->deviceLUIDValid) {
        fail(Status::UnsupportedDevice);
        return false;
    }
    sl::AdapterInfo adapterInfo{};
    adapterInfo.vkPhysicalDevice = physical;
    uint8_t luid[VK_LUID_SIZE];
    std::copy_n(id->deviceLUID, VK_LUID_SIZE, luid);
    adapterInfo.deviceLUID = luid;
    adapterInfo.deviceLUIDSizeInBytes = sizeof(luid);
    for (auto feature : features) {
        auto result = rt.api.supports(feature, adapterInfo);
        if (result != ok) {
            fail(failure(result));
            return false;
        }
    }
    return true;
}

uint32_t host_queues(const VkQueueFamilyProperties& family) noexcept {
    std::lock_guard lock(mutex);
    if (!rt.initialized) return family.queueCount;
    // The Streamline device creator appends queues after Plume's. Plume may
    // otherwise request every queue in a small dedicated compute family.
    auto extra = (family.queueFlags & VK_QUEUE_GRAPHICS_BIT) ? rt.graphicsQueues :
                 (family.queueFlags & VK_QUEUE_COMPUTE_BIT) ? rt.computeQueues : 0;
    if (family.queueCount > extra) return family.queueCount - extra;
    fail(Status::UnsupportedDevice);
    return 0;
}

bool created(VkDevice device, PFN_vkWaitSemaphores wait) noexcept {
    std::lock_guard lock(mutex);
    if (!rt.initialized) return true;
    rt.device = device;
    rt.wait = wait;
    if (!local_modules()) {
        fail(Status::UntrustedRuntime);
        return false;
    }
    for (auto feature : features) {
        bool loaded = false;
        if (rt.api.loaded(feature, loaded) != ok || !loaded) {
            fail(Status::UnsupportedDevice);
            return false;
        }
    }
    if (!device || !wait || !rt.api.plugins()) {
        fail(Status::MissingRuntime);
        return false;
    }
    sl::ReflexOptions reflex{};
    reflex.mode = sl::ReflexMode::eLowLatency;
    sl::ReflexState latency{};
    sl::PCLState pcl{};
    sl::DLSSGState state{};
    if (rt.api.configurePcl(sl::PCLOptions{}) != ok || rt.api.pcl(pcl) != ok ||
        rt.api.reflex(reflex) != ok || rt.api.latency(latency) != ok || !latency.lowLatencyAvailable ||
        rt.api.options(viewport, options(nullptr)) != ok || rt.api.state(viewport, state, nullptr) != ok ||
        !state.numFramesToGenerateMax) {
        fail(Status::UnsupportedDevice);
        return false;
    }
    rt.pingMessage = pcl.statsWindowMessage;
    rt.minDimension = state.minWidthOrHeight;
    rt.capable = true;
    return true;
}

bool immediate() noexcept {
    std::lock_guard lock(mutex);
    return rt.capable && rt.desired;
}

void before_resize() noexcept {
    std::lock_guard lock(mutex);
    if (!rt.initialized) return;
    deactivate();
    cancel_frames();
    if (rt.status == Status::Active) rt.status = Status::Ready;
    rt.usable = rt.acquired = false;
    rt.chain = VK_NULL_HANDLE;
}

void swapchain(VkSwapchainKHR chain, const VkSwapchainCreateInfoKHR& info, uint32_t buffers) noexcept {
    std::lock_guard lock(mutex);
    if (!rt.capable) return;
    rt.chain = chain;
    rt.width = info.imageExtent.width;
    rt.height = info.imageExtent.height;
    rt.format = info.imageFormat;
    rt.buffers = buffers;
    rt.usable = chain && buffers >= 2 && info.presentMode == VK_PRESENT_MODE_IMMEDIATE_KHR &&
        info.imageColorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR && rt.width && rt.height &&
        std::min(rt.width, rt.height) >= rt.minDimension;
    if (!rt.desired) return;
    rt.status = !rt.usable ? Status::UnsupportedDisplay : rt.paused ? Status::Paused : Status::Ready;
}

void acquired(VkResult result) noexcept {
    std::lock_guard lock(mutex);
    if (!rt.capable) return;
    rt.acquired = result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR;
    if (!rt.acquired) discard();
}

void submitted(const VkSubmitInfo& submit, VkResult result) noexcept {
    std::lock_guard lock(mutex);
    if (!rt.prepared || !rt.finalCommands) return;
    for (uint32_t i = 0; i < submit.commandBufferCount; ++i) {
        if (submit.pCommandBuffers[i] != rt.finalCommands) continue;
        const bool marked = finish_render(rt.presenting);
        rt.finalCommands = VK_NULL_HANDLE;
        if (!marked || result != VK_SUCCESS || !submit.waitSemaphoreCount || !submit.signalSemaphoreCount)
            fail(Status::RuntimeError);
        return;
    }
}

VkResult present(PFN_vkQueuePresentKHR call, VkQueue queue, const VkPresentInfoKHR* info) noexcept {
    std::shared_lock alive(lifetime);
    std::unique_lock lock(mutex);
    if (!rt.capable) {
        lock.unlock();
        return call(queue, info);
    }
    const bool correctChain = info && info->swapchainCount == 1 && info->pSwapchains &&
        *info->pSwapchains == rt.chain && info->waitSemaphoreCount;
    if (!correctChain || !rt.prepared || rt.finalCommands || !rt.presenting || !rt.acquired)
        discard();
    finish_render(rt.presenting);
    const auto frame = rt.presenting;
    const bool marked = markers(frame, PCLMarker::ePresentStart);
    if (rt.enabled && !marked) fail(Status::RuntimeError);
    // vkQueuePresentKHR may wait on a window message. Let the event pump
    // request suspension without holding up either thread, and defer changes
    // to SDK options until the intercepted call has returned.
    rt.presentingNow = true;
    lock.unlock();
    const auto result = call(queue, info);
    lock.lock();
    rt.presentingNow = false;
    // Even on a marker failure, retrieve the submitted frame's completion
    // fence before disabling generation or letting the UI reuse its images.
    const bool markerError = marked && !markers(frame, PCLMarker::ePresentEnd);
    const int error = asyncError.exchange(0, std::memory_order_acquire);
    if (rt.enabled) {
        rt.previous = frame.workload;
        rt.reset = false;
        observe();
    }
    if (markerError) fail(Status::RuntimeError);
    if (rt.pendingOff) deactivate();
    if (error == VK_ERROR_OUT_OF_DATE_KHR || result == VK_ERROR_OUT_OF_DATE_KHR) discard();
    else if (error < 0 || result < 0) fail(Status::RuntimeError);
    rt.presenting = {};
    rt.acquired = rt.prepared = false;
    return result == VK_SUCCESS && error == VK_ERROR_OUT_OF_DATE_KHR ? VK_ERROR_OUT_OF_DATE_KHR : result;
}

// Called before destroying either the device or its parent instance. Keep the
// interposer loaded until volk has released the last intercepted entry point.
void before_destroy() noexcept {
    std::unique_lock exclusive(lifetime);
    std::lock_guard lock(mutex);
    stop();
}
} // namespace plume
} // namespace caper::dlssg
