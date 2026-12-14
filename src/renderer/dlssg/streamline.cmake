# Compile the optional Windows path against the public MIT headers only.
# Runtime DLLs are user-supplied. Never search PATH or copy SDK binaries.
option(CAPER_ENABLE_DLSSG "Build Vulkan NVIDIA DLSS Frame Generation support" OFF)
set(CAPER_STREAMLINE_SDK "${ROOT}/external/streamline" CACHE PATH "NVIDIA Streamline 2.14.16 headers root")
set(CAPER_HAS_DLSSG OFF)

function(caper_attach_streamline target)
    if(CAPER_HAS_DLSSG)
        target_compile_definitions(${target} PRIVATE CAPER_HAS_DLSSG=1)
    endif()
endfunction()

if(NOT CAPER_ENABLE_DLSSG)
    return()
endif()
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR CMAKE_SYSTEM_PROCESSOR MATCHES "[Aa][Rr][Mm]")
    message(FATAL_ERROR "The optional Streamline 2.14.16 runtime requires Windows x64")
endif()
if(NOT EXISTS "${CAPER_STREAMLINE_SDK}/include/sl_dlss_g.h")
    message(FATAL_ERROR "CAPER_STREAMLINE_SDK must contain the Streamline 2.14.16 include directory")
endif()
set(CAPER_HAS_DLSSG ON)
caper_attach_streamline(plume)
caper_attach_streamline(rt64)
target_sources(plume PRIVATE "${CMAKE_CURRENT_LIST_DIR}/streamline.cpp")
target_include_directories(plume PRIVATE "${CMAKE_CURRENT_LIST_DIR}/..")
target_include_directories(plume SYSTEM PRIVATE "${CAPER_STREAMLINE_SDK}/include")
target_compile_definitions(plume PRIVATE CAPER_VERSION="${CAPER_VERSION}")

# Called after read_pinned_source() and before use_patched_source(). Match
# unique sites in the local build copy. Never alter the Plume submodule.
function(caper_plume_hook needle replacement)
    string(FIND "${source}" "${needle}" first)
    string(FIND "${source}" "${needle}" last REVERSE)
    if(first LESS 0 OR NOT first EQUAL last)
        message(FATAL_ERROR "Expected exactly one Vulkan hook site for ${needle}")
    endif()
    string(REPLACE "${needle}" "${replacement}" source "${source}")
    set(source "${source}" PARENT_SCOPE)
endfunction()

caper_plume_hook([[#include "plume_vulkan.h"]]
    [[#include "plume_vulkan.h"
#include "dlssg/streamline.hpp"]])

# Route instance/device creation and all intercepted swapchain calls through
# the same GIPA. volkLoadInstance loads device-level commands from it too.
caper_plume_hook([[VkResult res = volkInitialize();]]
    [[VkResult res = VK_SUCCESS;
        if (auto loader = caper::dlssg::plume::loader()) {
            volkInitializeCustom(loader);
        }
        else {
            res = volkInitialize();
        }]])

caper_plume_hook([[vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);]]
    [[if (caper::dlssg::plume::interposed()) {
            VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
            VkPhysicalDeviceProperties2 info{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
            vkGetPhysicalDeviceProperties2(physicalDevice, &info);
            if (!caper::dlssg::plume::adapter(physicalDevice, info)) return;
        }
        vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);]])

caper_plume_hook([[queueCreateInfo.queueCount = std::min(queueFamilyProperties[i].queueCount, MaxQueuesPerFamilyCount);]]
    [[queueCreateInfo.queueCount = std::min(caper::dlssg::plume::host_queues(queueFamilyProperties[i]), MaxQueuesPerFamilyCount);
                if (!queueCreateInfo.queueCount) return;]])

caper_plume_hook([[for (uint32_t i = 0; i < queueFamilyCount; i++) {
            for (uint32_t j = 0; j < queueFamilies[i].queues.size(); j++) {]]
    [[if (!caper::dlssg::plume::created(vk, vkWaitSemaphores)) {
            release();
            return;
        }
        for (uint32_t i = 0; i < queueFamilyCount; i++) {
            for (uint32_t j = 0; j < queueFamilies[i].queues.size(); j++) {]])

caper_plume_hook([[capabilities.presentWait = presentWaitSupported;]]
    [[capabilities.presentWait = presentWaitSupported && !caper::dlssg::plume::interposed();]])
caper_plume_hook([[if (immediatePresentModeSupported && !vsyncEnabled) {]]
    [[if (immediatePresentModeSupported && (!vsyncEnabled || caper::dlssg::plume::immediate())) {]])
caper_plume_hook([[bool VulkanSwapChain::resize() {]]
    [[bool VulkanSwapChain::resize() {
        caper::dlssg::plume::before_resize();]])
caper_plume_hook([[VulkanSwapChain::~VulkanSwapChain() {]]
    [[VulkanSwapChain::~VulkanSwapChain() {
        caper::dlssg::plume::before_resize();]])
# The Reflex plugin appends thread-local data to pNext at swapchain creation.
# Keep the persistent Plume descriptor clean across resize and thread changes.
caper_plume_hook([[VkResult res = vkCreateSwapchainKHR(commandQueue->device->vk, &createInfo, nullptr, &vk);]]
    [[auto swapchainInfo = createInfo;
        VkResult res = vkCreateSwapchainKHR(commandQueue->device->vk, &swapchainInfo, nullptr, &vk);]])
caper_plume_hook([[desc.textureCount = retrievedImageCount;]]
    [[desc.textureCount = retrievedImageCount;
        caper::dlssg::plume::swapchain(vk, createInfo, retrievedImageCount);]])
caper_plume_hook([[VkResult res = vkAcquireNextImageKHR(commandQueue->device->vk, vk, UINT64_MAX, interfaceSemaphore->vk, VK_NULL_HANDLE, textureIndex);]]
    [[VkResult res = vkAcquireNextImageKHR(commandQueue->device->vk, vk, UINT64_MAX, interfaceSemaphore->vk, VK_NULL_HANDLE, textureIndex);
        caper::dlssg::plume::acquired(res);]])
caper_plume_hook([[res = vkQueueSubmit(queue->vk, 1, &submitInfo, submitFence);]]
    [[res = vkQueueSubmit(queue->vk, 1, &submitInfo, submitFence);
            caper::dlssg::plume::submitted(submitInfo, res);]])
caper_plume_hook([[res = vkQueuePresentKHR(commandQueue->queue->vk, &presentInfo);]]
    [[res = caper::dlssg::plume::present(vkQueuePresentKHR, commandQueue->queue->vk, &presentInfo);]])

# Stop Streamline before the Vulkan device. Keep the DLL resident until
# the last proxy function (vkDestroyInstance) has completed.
caper_plume_hook([[vkDestroyDevice(vk, nullptr);]]
    [[caper::dlssg::plume::before_destroy();
            vkDestroyDevice(vk, nullptr);]])
caper_plume_hook([[VulkanInterface::~VulkanInterface() {
        if (instance != nullptr) {
            vkDestroyInstance(instance, nullptr);
        }
    }]]
    [[VulkanInterface::~VulkanInterface() {
        caper::dlssg::plume::before_destroy();
        if (instance != nullptr) {
            vkDestroyInstance(instance, nullptr);
        }
        if (caper::dlssg::plume::interposed()) volkFinalize();
        caper::dlssg::shutdown();
    }]])
