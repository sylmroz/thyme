module th.render_system.texture_manager;

namespace th {

TextureManager::TextureManager(TextureCreator texture_creator,
                               std::function<void(ImageMemoryImageView2)> add_to_deletion_queue)
    : m_texture_creator(std::move(texture_creator)), m_add_to_deletion_queue(std::move(add_to_deletion_queue)) {}

auto TextureManager::createTexture(const std::string& name, const TextureCreateInfo& texture_create_info)
        -> TextureData {
    const auto cache_lookup = std::ranges::find(m_textures, name, &TextureDataInternal::name);
    if (cache_lookup == m_textures.end() || cache_lookup->texture_create_info != texture_create_info) {
        if (cache_lookup != m_textures.end()) {
            const auto index = std::distance(m_textures.begin(), cache_lookup);
            m_add_to_deletion_queue(std::move(m_textures[index].memory_image_view2));
            m_textures.erase(cache_lookup);
        }
        const auto& texture = m_textures.emplace_back(
                std::move(m_texture_creator(texture_create_info, name)), texture_create_info, name);
        return TextureData{ .image = texture.memory_image_view2.image,
                            .image_view = texture.memory_image_view2.image_view,
                            .texture_data = texture.texture_create_info };
    }
    return TextureData{ .image = cache_lookup->memory_image_view2.image,
                        .image_view = cache_lookup->memory_image_view2.image_view,
                        .texture_data = cache_lookup->texture_create_info };
}

}// namespace th
