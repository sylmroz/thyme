module th.render_system.texture_manager;

namespace th {

auto TextureManager::createTexture(const std::string& name, const TextureCreateInfo& texture_create_info) -> TextureHandle {
    return TextureHandle{

    };
}

auto TextureManager::getTexture(const TextureHandle handle) const -> TextureData {
    return TextureData{
        .image = m_textures[handle.id].image
    };
}
}// namespace th
