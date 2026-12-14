#pragma once

#include "game_window.hpp"
#include "game_menu.hpp"
#include "scooby/ui_fonts.hpp"
#include "rhi/rt64_render_hooks.h"
// Volk has to be included before the ImGui Vulkan backend.
#include "plume_vulkan.h"
#include "imgui/backends/imgui_impl_vulkan.h"
#include <chrono>
#include <cstdio>

namespace caper {
// RT64 owns one presentation queue and one hook set per loaded renderer.
// ImGui is initialized before the first submission. Only that queue touches
// its state until RT64 joins the worker and calls the teardown hook.
struct Overlay {
    using Action=menu::Action;
    inline static Overlay* bound=nullptr;
    ImGuiContext* context=nullptr;
    VkDevice device=VK_NULL_HANDLE;
    VkRenderPass pass=VK_NULL_HANDLE;
    VkDescriptorPool pool=VK_NULL_HANDLE;
    std::atomic<bool> drawn{false},save_failed{false};
    std::mutex mutex;
    Preferences editing;
    Controls pending,latest;
    bool fresh=false;
    uint32_t pad_bits=0;
    bool visible=false, opening=false, capturing=false, changed=false;
    bool opened_by_pad=false;
    Action request=Action::none;
    int display_seconds=0;
    std::chrono::steady_clock::time_point last_frame{};

    void attach() {
        if(bound || RT64::GetRenderHookInit() || RT64::GetRenderHookDraw() || RT64::GetRenderHookDeinit())
            throw std::runtime_error("Renderer is already active");
        bound=this;
        RT64::SetRenderHooks(nullptr,[](RenderCommandList* commands,RenderFramebuffer* frame) {
            bound->draw(static_cast<VulkanCommandList*>(commands),frame);
        },[]{ bound->shutdown(); });
    }
    ~Overlay() {
        if(bound==this) {
            RT64::SetRenderHooks(nullptr,nullptr,nullptr);
            bound=nullptr;
        }
    }
    static void check_result(VkResult result) {
        if(result<0) std::fprintf(stderr,"Settings menu Vulkan error %d\n",int(result));
    }
    void init(RT64::Application& app) {
        auto* gpu=static_cast<VulkanDevice*>(app.device.get());
        auto* chain=static_cast<VulkanSwapChain*>(app.swapChain.get());
        auto* queue=chain->commandQueue;
        device=gpu->vk;
        IMGUI_CHECKVERSION();
        context=ImGui::CreateContext();
        auto& io=ImGui::GetIO();
        io.IniFilename=nullptr;
        io.LogFilename=nullptr;
        io.BackendFlags|=ImGuiBackendFlags_HasGamepad;
        io.ConfigInputTrickleEventQueue=false;
        scooby::ui::load_fonts(io);

        VkInstance instance=gpu->renderInterface->instance;
        if(!ImGui_ImplVulkan_LoadFunctions([](const char* name,void* user) {
            return vkGetInstanceProcAddr(*static_cast<VkInstance*>(user),name);
        },&instance)) throw std::runtime_error("Could not load Vulkan menu functions");

        const VkDescriptorPoolSize sampler{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1};
        VkDescriptorPoolCreateInfo desc{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        desc.flags=VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        desc.maxSets=1;
        desc.poolSizeCount=1;
        desc.pPoolSizes=&sampler;
        if(vkCreateDescriptorPool(device,&desc,nullptr,&pool)!=VK_SUCCESS)
            throw std::runtime_error("Could not allocate Vulkan menu descriptors");
        pass=VulkanGraphicsPipeline::createRenderPass(gpu,&chain->pickedSurfaceFormat.format,1,
                                                     VK_FORMAT_UNDEFINED,VK_SAMPLE_COUNT_1_BIT);
        if(!pass) throw std::runtime_error("Could not create Vulkan menu render pass");
        ImGui_ImplVulkan_InitInfo init{};
        init.Instance=instance;
        init.PhysicalDevice=gpu->physicalDevice;
        init.Device=device;
        init.QueueFamily=queue->familyIndex;
        init.Queue=queue->queue->vk;
        init.DescriptorPool=pool;
        init.RenderPass=pass;
        init.MinImageCount=2;
        init.ImageCount=std::max(2u,chain->getTextureCount());
        init.MSAASamples=VK_SAMPLE_COUNT_1_BIT;
        init.CheckVkResultFn=check_result;
        if(!ImGui_ImplVulkan_Init(&init))
            throw std::runtime_error("Could not initialize Vulkan menu");
        // The backend submits a command buffer when it first uploads the
        // font. Upload once here under Plume's actual queue lock.
        const std::scoped_lock lock(*queue->queue->mutex);
        if(!ImGui_ImplVulkan_CreateFontsTexture())
            throw std::runtime_error("Could not upload settings font");
    }
    void shutdown() {
        if(!context) return;
        ImGui::SetCurrentContext(context);
        if(ImGui::GetIO().BackendRendererUserData) ImGui_ImplVulkan_Shutdown();
        if(pool) vkDestroyDescriptorPool(device,pool,nullptr);
        if(pass) vkDestroyRenderPass(device,pass,nullptr);
        ImGui::DestroyContext(context);
        context=nullptr;
    }

    // All operations below that cross thread boundaries take the same lock.
    // No host configuration changes or presentation waits occur under it.
    void open(const Preferences& p,bool from_pad,std::vector<int> resolutions) {
        const std::scoped_lock lock(mutex);
        menu::display_sizes=std::move(resolutions);
        editing=p;
        opened_by_pad=from_pad;
        display_seconds=0;
        visible=opening=true;
        capturing=changed=false;
        request=Action::none;
        pending=latest={};
        fresh=false;
        pad_bits=0;
    }
    void sync(const Preferences& p) {
        const std::scoped_lock lock(mutex);
        editing.width=p.width;
        editing.height=p.height;
        editing.game.muted=p.game.muted;
        editing.fullscreen=p.fullscreen;
        editing.display_fullscreen=p.display_fullscreen;
        editing.display_width=p.display_width;
        editing.display_height=p.display_height;
        editing.display_fallback=p.display_fallback;
        editing.verified_display=p.verified_display;
    }
    void sync_controller(scooby::frontend::PadFamily family) {
        const std::scoped_lock lock(mutex);
        scooby::frontend::select_profile(editing.game,family);
        // Do not apply a button sampled from the previous controller to
        // the new profile while the overlay is waiting for its next frame.
        pending.pad=latest.pad={};
        pad_bits=0;
    }
    void end_display_prompt(bool auto_close) {
        const std::scoped_lock lock(mutex);
        display_seconds=0;
        if(auto_close) visible=false;
        capturing=false;
        request=Action::none;
    }
    void input(const Controls& state, int seconds) {
        const std::scoped_lock lock(mutex);
        display_seconds=seconds;
        latest=state;
        if(!fresh) {
            pending={};
            pad_bits=0;
            fresh=true;
        }
        // A quick key or click can begin and end between presented frames.
        for(size_t i=0;i<state.keys.size();++i) pending.keys[i]|=state.keys[i];
        pending.mouse_x=state.mouse_x;
        pending.mouse_y=state.mouse_y;
        pending.click|=state.click;
        pending.wheel+=state.wheel;
        pending.pad=state.pad;
        pad_bits|=state.buttons();
    }
    Action consume(Preferences& out,bool toggle,bool& edited,bool& modal) {
        const std::scoped_lock lock(mutex);
        if(toggle && !display_seconds && !capturing && request!=Action::quit) request=Action::resume;
        const auto result=request;
        edited=changed;
        modal=capturing || display_seconds!=0;
        if(changed) out=editing;
        if(result==Action::resume || result==Action::quit) visible=false;
        changed=false;
        request=Action::none;
        return result;
    }
    void put_input(ImGuiIO& io) {
        const auto& keys=pending.keys;
        const auto key=[&](ImGuiKey target,int i){io.AddKeyEvent(target,keys[i]);};
        key(ImGuiKey_Tab,9);
        key(ImGuiKey_Enter,13);
        key(ImGuiKey_Escape,27);
        key(ImGuiKey_Space,32);
        key(ImGuiKey_PageUp,33);
        key(ImGuiKey_PageDown,34);
        key(ImGuiKey_LeftArrow,37);
        key(ImGuiKey_UpArrow,38);
        key(ImGuiKey_RightArrow,39);
        key(ImGuiKey_DownArrow,40);
        const auto pad=[&](ImGuiKey target,int i){io.AddKeyEvent(target,(pad_bits&(1u<<i))!=0);};
        pad(ImGuiKey_GamepadDpadUp,0);
        pad(ImGuiKey_GamepadDpadDown,1);
        pad(ImGuiKey_GamepadDpadLeft,2);
        pad(ImGuiKey_GamepadDpadRight,3);
        pad(ImGuiKey_GamepadStart,4);
        pad(ImGuiKey_GamepadBack,5);
        pad(ImGuiKey_GamepadL1,8);
        pad(ImGuiKey_GamepadR1,9);
        pad(ImGuiKey_GamepadFaceDown,12);
        pad(ImGuiKey_GamepadFaceRight,13);
        pad(ImGuiKey_GamepadFaceLeft,14);
        pad(ImGuiKey_GamepadFaceUp,15);
        io.AddKeyEvent(ImGuiKey_GamepadLStickUp,pending.pad.sThumbLY>16000);
        io.AddKeyEvent(ImGuiKey_GamepadLStickDown,pending.pad.sThumbLY< -16000);
        io.AddKeyEvent(ImGuiKey_GamepadLStickLeft,pending.pad.sThumbLX< -16000);
        io.AddKeyEvent(ImGuiKey_GamepadLStickRight,pending.pad.sThumbLX>16000);
        io.AddMousePosEvent(pending.mouse_x*io.DisplaySize.x,pending.mouse_y*io.DisplaySize.y);
        io.AddMouseButtonEvent(0,pending.click);
        if(pending.wheel) io.AddMouseWheelEvent(0,pending.wheel);
        menu::raw_input(keys,pad_bits,latest.connected);
        // A second draw before the next poll keeps held buttons down but
        // must not repeat wheel events or an earlier quick tap.
        pending=latest;
        pending.wheel=0;
        pad_bits=latest.buttons();
        fresh=false;
    }
    void draw(VulkanCommandList* list,RenderFramebuffer* target) {
        drawn.store(true,std::memory_order_release);
        const std::scoped_lock lock(mutex);
        if(!visible || !target->getWidth() || !target->getHeight()) return;
        ImGui::SetCurrentContext(context);
        auto& io=ImGui::GetIO();
        io.DisplaySize=ImVec2(float(target->getWidth()),float(target->getHeight()));
        const auto now=std::chrono::steady_clock::now();
        io.DeltaTime=opening ? 1.f/60.f :
            std::clamp(std::chrono::duration<float>(now-last_frame).count(),.001f,.1f);
        last_frame=now;
        put_input(io);
        ImGui_ImplVulkan_NewFrame();
        ImGui::NewFrame();
        const auto action=menu::draw(editing,opening,true,opened_by_pad,display_seconds,save_failed.load());
        opening=false;
        capturing=menu::capturing();
        if(action==Action::apply) changed=true;
        if(action!=Action::none) request=action;
        ImGui::Render();
        list->checkActiveRenderPass();
        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(),list->vk);
    }
};
} // namespace caper
