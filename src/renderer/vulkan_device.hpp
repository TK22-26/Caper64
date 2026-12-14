#pragma once
// Included after Plume's Vulkan declarations in its generated translation unit.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace caper {
// RT64's raster shaders use dynamically indexed textures. Vulkan 1.2 made
// descriptor indexing part of the core API, but the individual bits remain
// optional. Check each candidate before Plume's normal preference scoring.
inline bool supports_rt64(VkPhysicalDevice gpu, const VkPhysicalDeviceProperties& properties) {
    uint32_t count=0;
    if(!vkGetPhysicalDeviceFeatures2 ||
       vkEnumerateDeviceExtensionProperties(gpu,nullptr,&count,nullptr)!=VK_SUCCESS) {
        std::fprintf(stderr,"Could not query Vulkan features for %s.\n",properties.deviceName);
        return false;
    }
    std::vector<VkExtensionProperties> extensions(count);
    if(vkEnumerateDeviceExtensionProperties(gpu,nullptr,&count,extensions.data())!=VK_SUCCESS) {
        std::fprintf(stderr,"Could not query Vulkan extensions for %s.\n",properties.deviceName);
        return false;
    }
    bool swapchain=false;
    bool indexing=properties.apiVersion>=VK_API_VERSION_1_2;
    for(const auto& extension:extensions) {
        swapchain|=std::strcmp(extension.extensionName,VK_KHR_SWAPCHAIN_EXTENSION_NAME)==0;
        indexing|=std::strcmp(extension.extensionName,VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME)==0;
    }
    if(!swapchain || !indexing) {
        std::fprintf(stderr,"Skipping %s. RT64 requires Vulkan %s.\n",properties.deviceName,
                     !swapchain ? "swapchain support" : "descriptor indexing");
        return false;
    }

    VkPhysicalDeviceDescriptorIndexingFeatures features{};
    features.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
    VkPhysicalDeviceFeatures2 query{};
    query.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    query.pNext=&features;
    vkGetPhysicalDeviceFeatures2(gpu,&query);

    std::string missing;
    auto require=[&](VkBool32 supported,const char* name) {
        if(!supported) {
            if(!missing.empty()) missing+=", ";
            missing+=name;
        }
    };
    require(features.descriptorBindingSampledImageUpdateAfterBind,"descriptorBindingSampledImageUpdateAfterBind");
    require(features.descriptorBindingPartiallyBound,"descriptorBindingPartiallyBound");
    require(features.descriptorBindingVariableDescriptorCount,"descriptorBindingVariableDescriptorCount");
    require(features.runtimeDescriptorArray,"runtimeDescriptorArray");
    require(features.shaderSampledImageArrayNonUniformIndexing,"shaderSampledImageArrayNonUniformIndexing");
    if(missing.empty()) return true;
    std::fprintf(stderr,"Skipping %s. Vulkan descriptor indexing lacks %s.\n",
                 properties.deviceName,missing.c_str());
    return false;
}
} // namespace caper
