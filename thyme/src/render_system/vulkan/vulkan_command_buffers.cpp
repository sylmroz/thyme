module;

#include <vulkan/vulkan_core.h>

module th.render_system.vulkan;

import std;

import th.core.logger;

namespace th {

VulkanCommandBuffer2::VulkanCommandBuffer2(const vk::raii::Device& device, const vk::CommandPool command_pool,
                                           const vk::Queue queue, std::function<void()> on_reset_fence, Logger& logger)
    : m_logger{ logger }, m_queue{ queue },
      m_command_buffer{ std::move(device.allocateCommandBuffers(vk::CommandBufferAllocateInfo{
                                                                        .commandPool = command_pool,
                                                                        .level = vk::CommandBufferLevel::ePrimary,
                                                                        .commandBufferCount = 1u,
                                                                })
                                          .front()) },
      m_fence{ device, vk::FenceCreateInfo{} }, m_on_reset_fence(on_reset_fence) {
    device.setDebugUtilsObjectNameEXT(
            vk::DebugUtilsObjectNameInfoEXT{ .objectType = vk::ObjectType::eCommandBuffer,
                                             .objectHandle = (std::uint64_t)(VkCommandBuffer)*m_command_buffer,
                                             .pObjectName = "my command buffer" });
}

auto VulkanCommandBuffer2::getBuffer(const vk::raii::Device& device) -> vk::CommandBuffer {
    start(device);
    return m_command_buffer;
}

void VulkanCommandBuffer2::reset(const vk::raii::Device& device) {
    if (m_state == State::Submitted) {
        if (device.waitForFences({ m_fence }, vk::True, std::numeric_limits<uint64_t>::max()) != vk::Result::eSuccess) {
            m_logger.error("Failed to wait for a complete fence");
            throw std::runtime_error("Failed to wait for a complete fence");
        }
        device.resetFences({ m_fence });
        m_on_reset_fence();
        m_hold_deletion_data.clear();
    }
    m_depend_semaphores.clear();
    m_command_buffer.reset();
    m_state = State::Idle;
}

void VulkanCommandBuffer2::start(const vk::raii::Device& device) {
    if (m_state == State::Recording) {
        return;
    }
    if (m_state == State::Submitted) {
        reset(device);
    }

    m_command_buffer.begin(vk::CommandBufferBeginInfo());
    m_state = State::Recording;
}

void VulkanCommandBuffer2::submit(const vk::PipelineStageFlags stage, const vk::Semaphore semaphore) {
    if (m_state != State::Recording) {
        throw std::runtime_error("Cannot submit to recording state");
    }
    m_command_buffer.end();

    m_queue.submit(
            vk::SubmitInfo{
                    .waitSemaphoreCount = static_cast<std::uint32_t>(m_depend_semaphores.size()),
                    .pWaitSemaphores = m_depend_semaphores.data(),
                    .pWaitDstStageMask = &stage,
                    .commandBufferCount = 1u,
                    .pCommandBuffers = &(*m_command_buffer),
                    .signalSemaphoreCount = 1u,
                    .pSignalSemaphores = &semaphore,
            },
            m_fence);
    m_state = State::Submitted;
}

void VulkanCommandBuffer2::waitFor(const vk::raii::Device& device, vk::Semaphore depend_semaphore) {
    start(device);
    m_depend_semaphores.emplace_back(std::move(depend_semaphore));
}

VulkanCommandBuffersPool2::VulkanCommandBuffersPool2(const vk::raii::Device& device, const vk::CommandPool command_pool,
                                                     const vk::Queue graphic_queue, const std::size_t capacity,
                                                     Logger& logger) {
    std::uint32_t i{ 0 };
    std::generate_n(std::back_inserter(m_command_buffers),
                    capacity,
                    [&device, command_pool, graphic_queue, &logger, &i, this]() mutable {
                        return VulkanCommandBuffer2{ device,
                                                     command_pool,
                                                     graphic_queue,
                                                     [index = i++, this] {
                                                         m_on_fence_reset.invoke(index);
                                                     },
                                                     logger };
                    });
}

}// namespace th
