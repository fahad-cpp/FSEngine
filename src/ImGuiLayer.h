#ifndef IMGUILAYER_H
#define IMGUILAYER_H
#include "Scene.h"
#include "vulkan/SwapchainContext.h"
#include <imgui.h>
#include <imgui_impl_vulkan.h>


class ImGuiLayer {
    VkDescriptorPool mDescriptorPool = VK_NULL_HANDLE;
    DeviceContext mDeviceContext{};

  public:
    void init(DeviceContext &deviceContext, SwapchainContext &swapchainContext);
    void shutdown();
    void beginFrame();
    void drawScenePanel(Scene &scene, float diff);
    void endFrame();
    void render(VkCommandBuffer);
    void handleInput(FS::Window &window);
};
#endif