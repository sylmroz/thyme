export module th.render_system.vulkan:command_buffers;

import std;

import vulkan;

import th.core.events;
import th.core.logger;
import :texture;

namespace th {

export class VulkanCommandBuffer2 {
    enum class State {
        Idle,
        Recording,
        Submitted
    };

public:
    VulkanCommandBuffer2(const vk::raii::Device& device, vk::CommandPool command_pool, vk::Queue queue,
                         std::function<void()> on_reset_fence, Logger& logger);

    [[nodiscard]] auto getBuffer(const vk::raii::Device& device) -> vk::CommandBuffer;

    [[nodiscard]] auto getFence() const -> vk::Fence {
        return m_fence;
    }

    void reset(const vk::raii::Device& device);
    void start(const vk::raii::Device& device);
    void submit(vk::PipelineStageFlags stage, vk::Semaphore semaphore);
    void waitFor(const vk::raii::Device& device, vk::Semaphore depend_semaphore);

    [[nodiscard]] auto isSubmitted() const -> bool {
        return m_state == State::Submitted;
    }

    void addToDeletionQueue(ImageMemoryImageView2 object) {
        m_hold_deletion_data.emplace_back(std::move(object));
    }

private:
    State m_state{ State::Idle };

    Logger& m_logger;

    vk::Queue m_queue;

    vk::raii::CommandBuffer m_command_buffer;
    vk::raii::Fence m_fence;
    std::vector<vk::Semaphore> m_depend_semaphores;
    std::vector<ImageMemoryImageView2> m_hold_deletion_data;

    std::function<void()> m_on_reset_fence;
};

export class VulkanCommandBuffersPool2 {
public:
    VulkanCommandBuffersPool2(const vk::raii::Device& device, vk::CommandPool command_pool, vk::Queue graphic_queue,
                              std::size_t capacity, Logger& logger);
    [[nodiscard]] auto get() -> VulkanCommandBuffer2& {
        auto& current_buffer = m_command_buffers[m_current];
        return current_buffer;
    }

    [[nodiscard]] auto size() const noexcept -> std::size_t {
        return m_command_buffers.size();
    }

    [[nodiscard]] auto currentIndex() const noexcept -> std::uint32_t {
        return m_current;
    }

    void waitFor(const vk::raii::Device& device, const vk::Semaphore depend_semaphore) {
        auto& current = get();
        current.waitFor(device, depend_semaphore);
    }

    void submit(const vk::Semaphore semaphore) {
        m_on_pre_submit.invoke(m_current);
        get().submit(vk::PipelineStageFlagBits::eColorAttachmentOutput, semaphore);
        m_current = (m_current + 1) % static_cast<std::uint32_t>(m_command_buffers.size());
    }

    void flush(const vk::raii::Device& device) {
        for (auto& buffer : m_command_buffers) {
            buffer.reset(device);
        }
    }

    void onFenceReset(std::function<void(std::uint32_t)> on_fence_reset) {
        m_on_fence_reset.subscribe(std::move(on_fence_reset));
    }

    void onPreSubmitReset(std::function<void(std::uint32_t)> on_pre_submit) {
        m_on_pre_submit.subscribe(std::move(on_pre_submit));
    }

private:
    std::uint32_t m_current{ 0 };
    std::vector<VulkanCommandBuffer2> m_command_buffers;
    EventTypeFunctionDispatcher<std::uint32_t> m_on_fence_reset;
    EventTypeFunctionDispatcher<std::uint32_t> m_on_pre_submit;
};

}// namespace th
