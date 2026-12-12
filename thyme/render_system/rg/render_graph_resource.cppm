export module th.render_system.render_graph:resource;

import std.compat;

import vulkan;

import th.render_system.vulkan;

namespace th {

export template <typename Resource>
struct RenderGraphId {
    std::uint32_t id{std::numeric_limits<std::uint32_t>::max()};

    [[nodiscard]] auto isValid() const noexcept -> bool  {
        return id == std::numeric_limits<std::uint32_t>::max();
    }
};

export template <typename T>
concept PersistentTextureInterface = requires(T pt, const ImageTransition& image_transition) {
    { pt.getImage() } noexcept -> std::same_as<vk::Image>;
    { pt.getImageView() } noexcept -> std::same_as<vk::ImageView>;
    { pt.getImageMemoryBarrier(image_transition) } noexcept -> std::same_as<vk::ImageMemoryBarrier2>;
    { pt.getResolution() } noexcept -> std::same_as<vk::Extent2D>;
};

class PersistentTexture {
    struct Ptr {
        virtual ~Ptr() = default;
        [[nodiscard]] virtual auto getImage() const noexcept -> vk::Image = 0;
        [[nodiscard]] virtual auto getImageView() const noexcept -> vk::ImageView = 0;
        [[nodiscard]] virtual auto getImageMemoryBarrier(const ImageTransition& transition) const noexcept
                -> vk::ImageMemoryBarrier2 = 0;
        [[nodiscard]] virtual auto getResolution() const noexcept -> vk::Extent2D = 0;
    };

    template <PersistentTextureInterface T>
    struct Impl: Ptr {
        explicit Impl(T& t) : m_t(t) {}
        [[nodiscard]] auto getImage() const noexcept -> vk::Image override {
            return m_t.get().getImage();
        };
        [[nodiscard]] auto getImageView() const noexcept -> vk::ImageView override {
            return m_t.get().getImageView();
        }
        [[nodiscard]] auto getImageMemoryBarrier(const ImageTransition& transition) const noexcept
                -> vk::ImageMemoryBarrier2 override {
            return m_t.get().getImageMemoryBarrier(transition);
        }
        [[nodiscard]] auto getResolution() const noexcept -> vk::Extent2D override {
            return m_t.get().getResolution();
        }


    private:
        std::reference_wrapper<T> m_t;
    };

public:
    explicit PersistentTexture(PersistentTextureInterface auto& t) : m_t(std::make_unique<Impl<std::remove_reference_t<decltype(t)>>>(t)) {}
    [[nodiscard]] auto getImage() const noexcept -> vk::Image {
        return m_t->getImage();
    };
    [[nodiscard]] auto getImageView() const noexcept -> vk::ImageView {
        return m_t->getImageView();
    }
    [[nodiscard]] auto getImageMemoryBarrier(const ImageTransition& transition) const noexcept -> vk::ImageMemoryBarrier2 {
        return m_t->getImageMemoryBarrier(transition);
    }
    [[nodiscard]] auto getResolution() const noexcept -> vk::Extent2D {
        return m_t->getResolution();
    }

private:
    std::unique_ptr<Ptr> m_t;
};

export struct RenderGraphPersistentTexture {
    PersistentTexture texture;
    std::string name;
};

export struct RenderGraphTransientTexture {
    TextureCreateInfo texture;
    std::string name;
};

export using RenderGraphTexture = std::variant<RenderGraphTransientTexture, RenderGraphPersistentTexture>;

export using RenderGraphTextureId = RenderGraphId<RenderGraphTexture>;



}