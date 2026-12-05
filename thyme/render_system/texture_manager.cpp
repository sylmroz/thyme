module th.render_system.texture_manager;

namespace th {

TextureManager::TextureManager(TextureCreator texture_creator) : m_texture_creator(std::move(texture_creator)) {}

auto TextureManager::createTexture(const std::string& name, const TextureCreateInfo& texture_create_info)
        -> TextureData {
    const auto cache_lookup = std::ranges::find(m_textures, name, &TextureDataInternal::name);
    if (cache_lookup == m_textures.end() || cache_lookup->texture_create_info != texture_create_info) {
        if (cache_lookup != m_textures.end()) {
            m_textures.erase(cache_lookup);
        }
        const auto& texture =
                m_textures.emplace_back(std::move(m_texture_creator(texture_create_info)), texture_create_info, name);
        return TextureData{ .image = texture.memory_image_view2.image,
                            .image_view = texture.memory_image_view2.image_view,
                            .texture_data = texture.texture_create_info };
    }
    return TextureData{ .image = cache_lookup->memory_image_view2.image,
                        .image_view = cache_lookup->memory_image_view2.image_view,
                        .texture_data = cache_lookup->texture_create_info };
}

}// namespace th
