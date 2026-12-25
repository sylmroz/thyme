export module th.core.application;

import std;
import vk_mem_alloc;
import vulkan;

import th.core.events;
import th.core.logger;
import th.scene.model;
import th.scene.camera;
import th.platform.imgui_context;
import th.platform.window_event_handler;
import th.platform.window;
import th.platform.glfw.glfw_window;
import th.render_system.vulkan;
import th.render_system.renderer;
import th.render_system.render_graph;
import th.gui;

namespace th {

export struct WindowedApplicationInitInfo {
    WindowConfig window_config;
};

export class WindowedApplication {
public:
    virtual ~WindowedApplication() = default;
    WindowedApplication(const WindowedApplicationInitInfo& windowed_application_init_info, Logger& logger);
    void run();

    virtual void update(float dt, RenderGraph& render_graph) = 0;

    [[nodiscard]] constexpr auto getMaxFramesInFlight() const noexcept -> std::uint32_t {
        return 2;
    }

    void sheduleDeletion(std::function<void()> on_delete);

    /*[[nodiscard]] auto createImage(TextureCreateInfo texture_create_info) -> ImageMemoryImageView2 {
        return createTexture(m_allocator, m_logical_device, std::move(texture_create_info));
    }*/

protected:
    WindowedApplicationInitInfo m_application_init_info;
    WindowEventsHandlers m_window_events_handlers;
    GlfwWindow m_window;
    VulkanFramework m_vulkan_framework;
    vk::raii::SurfaceKHR m_surface;

    PhysicalDevices2 m_physical_devices;
    std::uint32_t m_queue_family_index;
    vk::raii::Device m_logical_device;

    vma::raii::Allocator m_allocator;

    Renderer m_renderer;

    VulkanSwapchain2 m_swapchain;

    VulkanImGui m_vulkan_imgui;

    Logger& m_logger;
};

}// namespace th
