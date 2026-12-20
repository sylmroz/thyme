export module th.render_system.vulkan:swapchain;

import std;

import vulkan;

import th.core.logger;

import :device;
import :graphic_context;
import :utils;
import :command_buffers;
import :texture;

namespace th {

export struct SwapchainFrame {
    vk::Image image;
    vk::ImageView image_view;
};

export class SwapchainFrames {
public:
    SwapchainFrames() = default;
    explicit SwapchainFrames(const vk::raii::Device& device, const vk::raii::SwapchainKHR& swapchain,
                             vk::Format format);

    [[nodiscard]] auto getSwapchainFramesCount() const noexcept -> std::size_t {
        return m_images.size();
    }

    [[nodiscard]] auto getSwapchainFrame(const std::uint32_t index) noexcept -> SwapchainFrame {
        return getSwapchainFrameInternal(index);
    }
    [[nodiscard]] auto getSwapchainFrame(const std::uint32_t index) const noexcept -> SwapchainFrame {
        return getSwapchainFrameInternal(index);
    }

    [[nodiscard]] auto getImageMemoryBarrier(std::uint32_t i, const ImageTransition& transition)
            -> vk::ImageMemoryBarrier2;

    void transitImageLayout(std::uint32_t i, vk::CommandBuffer command_buffer, const ImageTransition& transition);

private:
    [[nodiscard]] auto getSwapchainFrameInternal(const std::uint32_t index) const -> SwapchainFrame {
        if (index >= m_images.size()) {
            constexpr auto message = "SwapChainFrames index out of range";
            throw std::out_of_range(message);
        }
        return SwapchainFrame{ .image = m_images[index], .image_view = m_image_views[index] };
    }

private:
    std::vector<vk::Image> m_images;
    std::vector<vk::raii::ImageView> m_image_views;
    std::vector<ImageLayoutTransitionState> m_transition_states;
};

export enum struct SwapChainCreationState {
    success,
    invalid_swapchain,
    invalid_size
};

export struct SwapChainFrameSemaphores {
    vk::Semaphore image_available_semaphore;
    vk::Semaphore image_rendering_semaphore;
};

export class VulkanSwapchain2 {
public:
    VulkanSwapchain2(const vk::raii::PhysicalDevice& physical_device, const vk::raii::Device& device,
                     std::uint32_t queue_family_index, vk::SurfaceKHR surface,
                     std::function<vk::Extent2D()> get_frame_buffer_size, Logger& logger);

    auto prepareFrame(const vk::raii::PhysicalDevice& physical_device, const vk::raii::Device& device)
            -> std::optional<SwapChainFrameSemaphores>;
    void submitFrame();

    [[nodiscard]] auto recreateSwapchain(const vk::raii::PhysicalDevice& physical_device,
                                         const vk::raii::Device& device) -> SwapChainCreationState;

    void transitImageLayout(vk::CommandBuffer command_buffer, const ImageTransition& transition);

    [[nodiscard]] auto getFormat() const -> vk::Format {
        return m_swapchain_format;
    }

    [[nodiscard]] auto getImageCount() const -> std::uint32_t {
        return static_cast<std::uint32_t>(m_swapchain_frames.getSwapchainFramesCount());
    }

    [[nodiscard]] auto getImage() const noexcept -> vk::Image;
    [[nodiscard]] auto getImageView() const noexcept -> vk::ImageView;
    [[nodiscard]] auto getResolution() const noexcept -> vk::Extent2D;
    [[nodiscard]] auto getImageMemoryBarrier(const ImageTransition& transition) noexcept -> vk::ImageMemoryBarrier2;

private:
    void createSwapchain(const vk::raii::PhysicalDevice& physical_device, const vk::raii::Device& device);
    [[nodiscard]] auto getExtent() const noexcept -> vk::Extent2D;

    std::uint32_t m_current_image_index{ 0 };
    vk::SurfaceKHR m_surface;
    std::function<vk::Extent2D()> m_get_frame_buffer_size;
    SwapChainSupportDetails m_swapchain_details;
    vk::Format m_swapchain_format;
    vk::Extent2D m_swapchain_frame_extent{};
    vk::raii::Queue m_presentation_queue;
    vk::raii::SwapchainKHR m_swapchain{ nullptr };
    SwapchainFrames m_swapchain_frames;
    std::vector<vk::raii::Semaphore> m_image_available_semaphores;
    std::vector<vk::raii::Semaphore> m_image_render_semaphores;
    std::uint32_t m_image_available_semaphore_index{ 0 };

    bool m_should_recreate_swapchain{ false };

    Logger& m_logger;
};

auto VulkanSwapchain2::getImage() const noexcept -> vk::Image {
    return m_swapchain_frames.getSwapchainFrame(m_current_image_index).image;
}

auto VulkanSwapchain2::getImageView() const noexcept -> vk::ImageView {
    return m_swapchain_frames.getSwapchainFrame(m_current_image_index).image_view;
}

auto VulkanSwapchain2::getResolution() const noexcept -> vk::Extent2D {
    return m_swapchain_frame_extent;
}

auto VulkanSwapchain2::getImageMemoryBarrier(const ImageTransition& transition) noexcept -> vk::ImageMemoryBarrier2 {
    return m_swapchain_frames.getImageMemoryBarrier(m_current_image_index, transition);
}

}// namespace th
