export module th.render_system.vulkan:imgui;

import imgui;
import vulkan;
import glfw;

import th.platform.glfw.glfw_window;
import th.core.logger;
import th.platform.imgui_context;
import th.gui;

import :device;
import :graphic_context;
import :utils;

namespace th {


export struct VulkanImGuiInitInfo {
    vk::Instance instance;
    std::uint32_t queue_family;
    std::uint32_t image_count;
    vk::Format surface_format;
};

export class VulkanImGui final {
public:
    explicit VulkanImGui(const vk::raii::PhysicalDevice& physical_device, const vk::raii::Device& logical_device,
                         const GlfwWindow& window, VulkanImGuiInitInfo init_info, Logger& logger);

    VulkanImGui(VulkanImGui&& other) noexcept = delete;
    auto operator=(VulkanImGui&& other) noexcept -> VulkanImGui& = delete;
    VulkanImGui(const VulkanImGui& other) = delete;
    auto operator=(const VulkanImGui& other) -> VulkanImGui& = delete;

    void render(vk::CommandBuffer command_buffer);

    void start() const;

    ~VulkanImGui() noexcept;

private:
    vk::raii::PipelineCache m_pipelineCache;
    vk::raii::DescriptorPool m_descriptorPool;
    vk::Format m_surface_format;
    vk::raii::Queue m_queue;
    Logger& m_logger;
};

}// namespace th
