module;

module th.render_system.renderer;

namespace th {

Renderer::Renderer(const vk::raii::Device& device, const std::uint32_t graphic_queue_index,
                   const std::uint32_t max_frames_in_flight, Logger& logger)
    : m_command_pool(device.createCommandPool(
              vk::CommandPoolCreateInfo{ .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
                                         .queueFamilyIndex = graphic_queue_index })),
      m_queue(device.getQueue(graphic_queue_index, 0)),
      m_command_buffers_pool(device, m_command_pool, m_queue, max_frames_in_flight, logger),
      m_deletion_scheduler(max_frames_in_flight) {
    m_command_buffers_pool.onPreSubmitReset([this](const std::uint32_t current_queue) {
        m_deletion_scheduler.setCurrentDeletionQueue(current_queue);
    });
    m_command_buffers_pool.onFenceReset([this](const std::uint32_t queue_index) {
        m_deletion_scheduler.purgeQueue(queue_index);
    });
    logger.debug("Renderer created");
}

void Renderer::beginFrame(const vk::raii::Device& device, const vk::Semaphore frame_semaphore) {
    m_command_buffers_pool.waitFor(device, frame_semaphore);
}

void Renderer::draw(const vk::raii::Device& device, RenderGraph& render_graph, const vk::Extent2D resolution) {
    render_graph.compile();
    const auto command_buffer = m_command_buffers_pool.get().getBuffer(device);
    setCommandBufferFrameSize(command_buffer, resolution);
    const auto vulkan_driver = VulkanDriver{};
    render_graph.execute(vulkan_driver, command_buffer, getCurrentFrameIndex(), m_meshes, resolution);
}

void Renderer::endFrame(const vk::Semaphore frame_render_semaphore) {
    m_command_buffers_pool.submit(frame_render_semaphore);
}

}// namespace th
