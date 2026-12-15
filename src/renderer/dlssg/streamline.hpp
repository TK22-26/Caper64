#ifndef CAPER_DLSSG_STREAMLINE_HPP
#define CAPER_DLSSG_STREAMLINE_HPP

#include <cstdint>

namespace caper::dlssg {
// Active requires a presentation report from the driver. Ready only means the
// device, plugins, display and settings passed initialization.
enum class Status : uint8_t {
    Unavailable, Off, RestartRequired, MissingRuntime, UntrustedRuntime,
    HardwareSchedulingOff, UnsupportedDriver, UnsupportedDevice, UnsupportedDisplay,
    Initializing, Ready, Paused, WaitingForInputs, Active, RuntimeError
};

#if defined(CAPER_HAS_DLSSG) && CAPER_HAS_DLSSG
// Configure once before the first Vulkan call. Changing the loader requires
// rebuilding the renderer. A request for Off stops generation immediately.
void configure(bool enabled) noexcept;
void request(bool enabled) noexcept;
void suspend(bool suspended) noexcept;
bool requested() noexcept;
bool supported() noexcept;
bool restart_required() noexcept;
Status status() noexcept;
const char* reason() noexcept;
void shutdown() noexcept;

// One real simulation maps to one RT64 workload. Duplicated VI interrupts
// must never advance the frame token. No marker can manufacture missing work.
void simulation_begin() noexcept;
void simulation_record(uint32_t displayList) noexcept;
void simulation_submit(uint64_t workloadId, uint32_t displayList = 0) noexcept;
void cancel_simulation() noexcept;
bool latency_message(uint32_t message) noexcept;
void render_begin(uint64_t workloadId) noexcept;
void present_workload(uint64_t workloadId) noexcept;
bool wants_inputs() noexcept;
void skip() noexcept;
#else
inline void configure(bool) noexcept {}
inline void request(bool) noexcept {}
inline void suspend(bool) noexcept {}
inline bool requested() noexcept { return false; }
inline bool supported() noexcept { return false; }
inline bool restart_required() noexcept { return false; }
inline Status status() noexcept { return Status::Unavailable; }
inline const char* reason() noexcept { return "DLSS Frame Generation is unavailable in this build."; }
inline void shutdown() noexcept {}
inline void simulation_begin() noexcept {}
inline void simulation_record(uint32_t) noexcept {}
inline void simulation_submit(uint64_t, uint32_t = 0) noexcept {}
inline void cancel_simulation() noexcept {}
inline bool latency_message(uint32_t) noexcept { return false; }
inline void render_begin(uint64_t) noexcept {}
inline void present_workload(uint64_t) noexcept {}
inline bool wants_inputs() noexcept { return false; }
inline void skip() noexcept {}
#endif

inline bool active() noexcept { return status() == Status::Active; }
} // namespace caper::dlssg
#endif

// Include again after Plume/volk to access the Vulkan calls. The simulation
// boundary and ordinary builds do not need Vulkan or Streamline headers.
#if defined(CAPER_HAS_DLSSG) && CAPER_HAS_DLSSG && defined(VK_VERSION_1_0) && !defined(CAPER_DLSSG_VULKAN_HPP)
#define CAPER_DLSSG_VULKAN_HPP
namespace caper::dlssg {
struct Image {
    VkImage image{};
    VkImageView view{};
    VkDeviceMemory memory{};
    VkFormat format{};
    VkImageLayout layout{};
    uint32_t width{}, height{};
    VkImageUsageFlags usage{};
};

struct Camera {
    // Row vectors and row-major matrices, no jitter. Vertical FOV in radians.
    float cameraToClip[16]{}, clipToCamera[16]{}, clipToPrevClip[16]{}, prevClipToClip[16]{};
    float position[3]{}, up[3]{}, right[3]{}, forward[3]{};
    float nearZ{}, farZ{}, fovY{}, aspect{};
    bool inverted{};
};

struct Inputs {
    // Dense current-to-previous pixel motion (+Y down), including camera and
    // object motion. UI color is premultiplied. UI alpha alone is also valid.
    Image depth, motion, hudless, ui;
    Camera camera;
    bool reset{};
};

// Supply one set per acquired image, after recording the final transitions.
// Keep the tagged images alive until the present worker has waited for them.
bool prepare(VkCommandBuffer commands, const Inputs& inputs) noexcept;
bool wait_for_inputs(VkDevice device) noexcept;
bool already_presented(uint64_t workloadId) noexcept;

namespace plume {
PFN_vkGetInstanceProcAddr loader() noexcept;
bool interposed() noexcept;
bool adapter(VkPhysicalDevice physical, const VkPhysicalDeviceProperties2& info) noexcept;
uint32_t host_queues(const VkQueueFamilyProperties& family) noexcept;
bool created(VkDevice device, PFN_vkWaitSemaphores wait) noexcept;
bool immediate() noexcept;
void before_resize() noexcept;
void swapchain(VkSwapchainKHR chain, const VkSwapchainCreateInfoKHR& info, uint32_t buffers) noexcept;
void acquired(VkResult result) noexcept;
void submitted(const VkSubmitInfo& submit, VkResult result) noexcept;
VkResult present(PFN_vkQueuePresentKHR present, VkQueue queue, const VkPresentInfoKHR* info) noexcept;
void before_destroy() noexcept;
} // namespace plume
} // namespace caper::dlssg
#endif
