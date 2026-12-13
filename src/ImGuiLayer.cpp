#include "ImGuiLayer.h"
#include <vector>

void ImGuiLayer::init(DeviceContext &deviceContext, SwapchainContext &swapchainContext) {
    mDeviceContext                             = deviceContext;
    std::vector<VkDescriptorPoolSize> poolSize = {
        VkDescriptorPoolSize{
            .type            = VK_DESCRIPTOR_TYPE_SAMPLER,
            .descriptorCount = MAX_FRAMES_IN_FLIGHT * IMGUI_IMPL_VULKAN_MINIMUM_SAMPLER_POOL_SIZE,
        },
        VkDescriptorPoolSize{
            .type            = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
            .descriptorCount = MAX_FRAMES_IN_FLIGHT * IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE,
        },
    };
    const uint32_t maxSets = IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE + IMGUI_IMPL_VULKAN_MINIMUM_SAMPLER_POOL_SIZE;
    mDescriptorPool        = createDescriptorPool(deviceContext, poolSize, maxSets);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplVulkan_InitInfo imguiInfo{};
    imguiInfo.Instance                                                             = deviceContext.instance;
    imguiInfo.PhysicalDevice                                                       = deviceContext.physicalDevice;
    imguiInfo.Device                                                               = deviceContext.device;
    imguiInfo.QueueFamily                                                          = getQueueFamilyIndex(deviceContext, VK_QUEUE_GRAPHICS_BIT);
    imguiInfo.Queue                                                                = deviceContext.graphicsQueue;
    imguiInfo.DescriptorPool                                                       = mDescriptorPool;
    imguiInfo.MinImageCount                                                        = 2;
    imguiInfo.ImageCount                                                           = swapchainContext.imageCount;
    imguiInfo.UseDynamicRendering                                                  = true;
    imguiInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType                   = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    imguiInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount    = 1;
    imguiInfo.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &swapchainContext.surfaceFormat.format;
    imguiInfo.PipelineInfoMain.PipelineRenderingCreateInfo.depthAttachmentFormat   = VK_FORMAT_D32_SFLOAT;

    ImGui_ImplVulkan_Init(&imguiInfo);

    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGui::StyleColorsClassic();
}
void ImGuiLayer::shutdown() {
    ImGui_ImplVulkan_Shutdown();
    ImGui::DestroyContext();
    vkDestroyDescriptorPool(mDeviceContext.device, mDescriptorPool, nullptr);
}
void ImGuiLayer::beginFrame() {
    ImGui_ImplVulkan_NewFrame();
    ImGui::NewFrame();
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
}
void ImGuiLayer::drawScenePanel(Scene &scene, float diff) {
    // keep frame times in static ring buffer and initialize linear imgui buffer with it
    constexpr uint32_t FRAME_COUNT = 256;
    static float ringBuffer[FRAME_COUNT]{ 0.f };
    static float imguiFrames[FRAME_COUNT]{ 0.f };
    static uint32_t ringIndex = 0;

    std::fill_n(imguiFrames, FRAME_COUNT, 0.f);
    ringBuffer[ringIndex] = diff;
    ringIndex             = ++ringIndex % FRAME_COUNT;

    uint32_t index = ringIndex + 1;
    for (uint32_t i = 0; i < FRAME_COUNT; ++i) {
        imguiFrames[i] = ringBuffer[index];
        index          = ++index % FRAME_COUNT;
    }

    ImGui::Begin("FSEngine");
    ImGui::PlotLines(" ", imguiFrames, FRAME_COUNT, 0, "FRAMETIME", FLT_MIN, FLT_MAX, ImVec2(256, 100));
    ImGui::Text("%.2f ms", diff);
    ImGui::Text("%.2f FPS", (1000.f / diff));
    if (ImGui::TreeNode("Entities")) {
        for (uint32_t i = 0; i < scene.entities.size(); i++) {
            const std::string label = "Entity " + std::to_string(i);
            if (ImGui::TreeNode(label.c_str())) {
                if (ImGui::TreeNode("Transform")) {
                    Transform &transform = scene.entities[i].transform;
                    ImGui::DragFloat3("position", &transform.position.x, 1.f / 10.f, -100.f, 100.f);
                    ImGui::DragFloat3("rotation", &transform.rotation.x, 1.f / radians(360), radians(0), radians(360));
                    ImGui::DragFloat("scale", &transform.scale, 1.f / 100.f, 0.f, 100.f);

                    ImGui::TreePop();
                }
                ImGui::TreePop();
            }
        }
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Lights")) {
        for (uint32_t i = 0; i < scene.lights.size(); ++i) {
            const std::string label = "Light " + std::to_string(i);
            if (ImGui::TreeNode(label.c_str())) {
                Light &light = scene.lights[i];
                ImGui::DragFloat3("Vec", &light.vec.x, 1.f / 10.f, -100.f, 100.f);
                ImGui::DragFloat("radius", &light.radius, 1.f / 10.f, 0.f, 100.f);
                ImGui::DragFloat("illumination", &light.illum, 1.f / 100.f, 0.f, 1.f);
                ImGui::TreePop();
            }
        }
        ImGui::TreePop();
    }
    ImGui::End();
}
void ImGuiLayer::endFrame() {
    ImGui::EndFrame();
}
void ImGuiLayer::render(VkCommandBuffer commandBuffer) {
    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);
}
void ImGuiLayer::handleInput(FS::Window &window) {
    FS::RenderState &renderState = window.getRenderState();
    FS::Input &input             = window.getInput();
    ImGuiIO &io                  = ImGui::GetIO();
    io.DisplaySize               = ImVec2(
        static_cast<float>(renderState.width),
        static_cast<float>(renderState.height));

    io.DisplayFramebufferScale = ImVec2(
        1.f, 1.f);

    FS::Vector2 cursorPos = window.getCursorPos(true);
    bool leftMouseDown    = input.isDown(FS::MOUSE_BUTTON_LEFT);
    bool rightMouseDown   = input.isDown(FS::MOUSE_BUTTON_RIGHT);
    io.AddMousePosEvent(cursorPos.x, cursorPos.y);
    io.AddMouseButtonEvent(0, leftMouseDown);
    io.AddMouseButtonEvent(1, rightMouseDown);
}