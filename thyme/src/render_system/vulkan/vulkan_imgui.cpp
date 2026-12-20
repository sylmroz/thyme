module;

module th.render_system.vulkan;

import std;
import imgui;
import vulkan;

namespace th {

constexpr auto g_descriptorSets = { vk::DescriptorPoolSize(vk::DescriptorType::eSampler, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eCombinedImageSampler, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eSampledImage, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eStorageImage, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eUniformTexelBuffer, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eStorageTexelBuffer, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eUniformBuffer, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eStorageBuffer, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eUniformBufferDynamic, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eStorageBufferDynamic, 1000),
                                    vk::DescriptorPoolSize(vk::DescriptorType::eInputAttachment, 1000) };

VulkanImGui::VulkanImGui(const vk::raii::PhysicalDevice& physical_device, const vk::raii::Device& logical_device,
                         const GlfwWindow& window, VulkanImGuiInitInfo init_info, Logger& logger)
    : m_pipelineCache{ logical_device.createPipelineCache(vk::PipelineCacheCreateInfo{}) },
      m_descriptorPool{ createDescriptorPool(logical_device, g_descriptorSets) },
      m_surface_format(init_info.surface_format), m_queue(logical_device.getQueue(init_info.queue_family, 0)),
      m_logger{ logger } {
    logger.debug("Create Gui Class");
    [[maybe_unused]] static ImGuiContext im_gui_context;
    ImGui_ImplGlfw_InitForVulkan(window.getHandler().get(), true);
    ImGui_ImplVulkan_InitInfo info{};
    info.Instance = init_info.instance;
    info.PhysicalDevice = *physical_device;
    info.Device = *logical_device;
    info.QueueFamily = init_info.queue_family;
    info.Queue = *m_queue;

    info.PipelineCache = *m_pipelineCache;
    info.DescriptorPool = *m_descriptorPool;
    info.MinImageCount = init_info.image_count;
    info.ImageCount = init_info.image_count;
    info.UseDynamicRendering = true;
    info.PipelineInfoMain =
            ImGui_ImplVulkan_PipelineInfo{ .Subpass = vk::SubpassExternal,
                                           .PipelineRenderingCreateInfo = vk::PipelineRenderingCreateInfo{
                                                   .colorAttachmentCount = 1,
                                                   .pColorAttachmentFormats = &m_surface_format,
                                           } };
    info.Allocator = nullptr;
    info.CheckVkResultFn = [](const auto vk_result) -> auto {
        if (static_cast<vk::Result>(vk_result) == vk::Result::eSuccess) {
            return;
        }
        // m_logger.error("CheckVkResultFn: {}", static_cast<int>(vkResult));
    };
    ImGui_ImplVulkan_Init(&info);
}

void VulkanImGui::render(const vk::CommandBuffer command_buffer) {

    ImGui::Render();

    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), command_buffer);
    // Update and Render additional Platform Windows
    if (const auto io = ImGui::GetIO(); io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
    }
}

void VulkanImGui::start() const {
    ImGui_ImplVulkan_NewFrame();

    ImGui_ImplGlfw_NewFrame();

    ImGui::NewFrame();
}

VulkanImGui::~VulkanImGui() noexcept {
    m_logger.debug("Destroy Gui Class");

    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
}

}// namespace th