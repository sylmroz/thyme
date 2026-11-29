export module th.render_system.texture_manager;

import std;

import vulkan;

import th.render_system.vulkan;

namespace th {

export struct TextureHandle {
    std::uint32_t id;
};

export struct TextureData {
    vk::Image image;
    vk::ImageView image_view;
    //
    vk::Extent3D extent;
    vk::Format format;
    vk::ImageUsageFlags usage;
    vk::ImageCreateFlags flags;
    vk::ImageUsageFlags image_usage_flags;
    vk::MemoryPropertyFlags memory_property_flags;
    vk::ImageAspectFlags aspect_flags;
    vk::SampleCountFlagBits msaa;
    vk::ImageTiling tiling;
    std::uint32_t mip_levels;
};

export struct TextureCreateInfo {
    vk::Extent3D extent;
    vk::Format format;
    vk::ImageUsageFlags usage;
    vk::ImageCreateFlags flags;
    vk::ImageUsageFlags image_usage_flags;
    vk::MemoryPropertyFlags memory_property_flags;
    vk::ImageAspectFlags aspect_flags;
    vk::SampleCountFlagBits msaa;
    vk::ImageTiling tiling;
    std::uint32_t mip_levels;
};

struct TextureDataInternal {
    ImageMemoryImageView2 memory_image_view2;
    TextureCreateInfo texture_create_info;
    std::string name;
};

export class TextureManager {
public:
    [[nodiscard]] auto createTexture(const std::string& name, const TextureCreateInfo& texture_create_info) -> TextureHandle;
    [[nodiscard]] auto getTexture(TextureHandle handle) const -> TextureData;
private:
    std::vector<ImageMemoryImageView2> m_textures;
};

}
