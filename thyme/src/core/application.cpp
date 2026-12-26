module;

module th.core.application;

import glm;
import nlohmann.json;
import vulkan;

import th.core.events;
import th.platform.window;
import th.platform.window_event_handler;
import th.platform.window_settings;
import th.platform.glfw.glfw_window;
import th.render_system.vulkan;
import th.render_system.render_graph;
import th.render_system.passes;
import th.render_system.texture_manager;

namespace th {

using namespace std::string_view_literals;

WindowedApplication::WindowedApplication(const WindowedApplicationInitInfo& windowed_application_init_info,
                                         Logger& logger)
    : m_application_init_info(windowed_application_init_info),
      m_window(windowed_application_init_info.window_config, m_window_events_handlers, logger),
      m_vulkan_framework(VulkanFramework::create<GlfwWindow>(
              VulkanFramework::InitInfo{ .app_name = windowed_application_init_info.window_config.name,
                                         .engine_name = windowed_application_init_info.window_config.name },
              logger)),
      m_surface(m_window.createSurface(m_vulkan_framework.getInstance(), logger)),
      m_physical_devices(filterDevices(m_vulkan_framework.getPhysicalDevices(), m_surface, logger), logger),
      m_queue_family_index(selectQueueFamilyIndex(*m_physical_devices.current(),
                                                  vk::QueueFlagBits::eGraphics | vk::QueueFlagBits::eTransfer
                                                          | vk::QueueFlagBits::eCompute,
                                                  *m_surface)),
      m_logical_device(createLogicalDevice(m_physical_devices.current(), m_queue_family_index, logger)),
      m_allocator(m_vulkan_framework.getInstance(),
                  m_logical_device,
                  vma::AllocatorCreateInfo{
                          .flags = vma::AllocatorCreateFlagBits::eBufferDeviceAddress,
                          .physicalDevice = m_physical_devices.current(),
                  }),
      m_renderer(m_logical_device, m_queue_family_index, getMaxFramesInFlight(), logger),
      m_swapchain(
              m_physical_devices.current(),
              m_logical_device,
              m_queue_family_index,
              m_surface,
              [window = &m_window] {
                  const auto fbs = window->getFrameBufferSize();
                  return vk::Extent2D{ .width = fbs.x, .height = fbs.y };
              },
              logger),
      m_vulkan_imgui(m_physical_devices.current(),
                     m_logical_device,
                     m_window,
                     VulkanImGuiInitInfo{ .instance = m_vulkan_framework.getInstance(),
                                          .queue_family = m_queue_family_index,
                                          .image_count = m_swapchain.getImageCount(),
                                          .surface_format = m_swapchain.getFormat() },
                     logger),
      m_logger(logger) {}

void WindowedApplication::run() {
    m_logger.info("Start application {}"sv, m_application_init_info.window_config.name);
    auto getDT = [old_time = std::chrono::system_clock::now()]() mutable {
        const auto current_time = std::chrono::system_clock::now();
        const auto dt = std::chrono::duration<float>(current_time - old_time);
        old_time = current_time;
        return dt.count();
    };

    std::array<Vertex, 4> rect_vertices;

    rect_vertices[0].pos = { 0.5, -0.5, 0, 1 };
    rect_vertices[1].pos = { 0.5, 0.5, 0, 1 };
    rect_vertices[2].pos = { -0.5, -0.5, 0, 1 };
    rect_vertices[3].pos = { -0.5, 0.5, 0, 1 };
    rect_vertices[0].color = { 0, 0, 0, 1 };
    rect_vertices[1].color = { 0.5, 0.5, 0.5, 1 };
    rect_vertices[2].color = { 1, 0, 0, 1 };
    rect_vertices[3].color = { 0, 1, 0, 1 };

    std::array<std::uint32_t, 6> rect_indices;

    rect_indices[0] = 0;
    rect_indices[1] = 1;
    rect_indices[2] = 2;

    rect_indices[3] = 2;
    rect_indices[4] = 1;
    rect_indices[5] = 3;

    m_renderer.addMesh(GpuStaticMesh::create(m_allocator,
                                             m_logical_device,
                                             m_renderer.m_command_pool,
                                             m_logical_device.getQueue(m_queue_family_index, 0),
                                             rect_indices,
                                             rect_vertices));

    TextureManager texture_manager(
            [this](const TextureCreateInfo& texture_create_info, std::string_view debug_name) {
                return createTexture(m_allocator, m_logical_device, texture_create_info, debug_name);
            },
            [this](ImageMemoryImageView2 image_memory_image_view2) {
                m_renderer.putObjectToDeletionQueue(std::move(image_memory_image_view2));
            });

    m_window_events_handlers.addEventListener<WindowResizedEvent>([this](WindowResizedEvent) {
        m_renderer.flush(m_logical_device);
    });

    while (!m_window.shouldClose()) {
        m_window.poolEvents();

        if (m_window.isMinimalized()) {
            continue;
        }
        m_vulkan_imgui.start();
        const auto wait_for_frame_semaphore = m_swapchain.prepareFrame(m_physical_devices.current(), m_logical_device);
        if (!wait_for_frame_semaphore.has_value()) {
            continue;
        }
        RenderGraph render_graph(
                { .get_or_create_texture = [&texture_manager](const std::string& name,
                                                              const TextureCreateInfo& texture_create_info) {
                    return texture_manager.createTexture(name, texture_create_info);
                } });
        update(getDT(), render_graph);
        const auto swapchain_rg_resource = render_graph.addTextureResource("swapchain", m_swapchain);
        render_graph.addPass("present", [swapchain_rg_resource](RenderGraphBuilder& builder) {
            builder.read(swapchain_rg_resource,
                         ImageTransition{ .layout = vk::ImageLayout::ePresentSrcKHR,
                                          .pipeline_stage = vk::PipelineStageFlagBits2::eBottomOfPipe });

            return ExecutePass([=](const RenderGraphContext&, vk::CommandBuffer) -> void {});
        });

        m_renderer.beginFrame(m_logical_device, wait_for_frame_semaphore.value().image_available_semaphore);
        m_renderer.draw(m_logical_device, render_graph, m_swapchain.getResolution());
        m_renderer.endFrame(wait_for_frame_semaphore.value().image_rendering_semaphore);

        m_swapchain.submitFrame();
    }

    m_logical_device.waitIdle();
}

void WindowedApplication::scheduleDeletion(std::function<void()> on_delete) {
    
}

}// namespace th
