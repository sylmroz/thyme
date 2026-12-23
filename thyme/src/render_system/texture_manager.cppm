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
    TextureCreateInfo texture_data;
};

struct TextureDataInternal {
    ImageMemoryImageView2 memory_image_view2;
    TextureCreateInfo texture_create_info;
    std::string name;
};

export class TextureManager {
public:
    using TextureCreator = std::function<ImageMemoryImageView2(TextureCreateInfo, std::string_view)>;
    explicit TextureManager(TextureCreator texture_creator, std::function<void(ImageMemoryImageView2)> add_to_deletion_queue);

    [[nodiscard]] auto createTexture(const std::string& name, const TextureCreateInfo& texture_create_info)
            -> TextureData;

private:
    TextureCreator m_texture_creator;
    std::function<void(ImageMemoryImageView2&&)> m_add_to_deletion_queue;
    std::vector<TextureDataInternal> m_textures;
};

}// namespace th
