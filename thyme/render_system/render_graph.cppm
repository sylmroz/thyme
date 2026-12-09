export module th.render_system.render_graph;

import std;
import vulkan;

import th.render_system.vulkan;
import th.render_system.texture_manager;

export namespace th {

struct RenderGraphResource {
    std::uint32_t id;
};

enum struct AccessType {
    Read,
    Write
};

struct RenderGraphResourceTransition {
    ImageTransition transition;
    AccessType access_type;
};

struct RenderGraphImageResource {
    RenderGraphResource resource;
    RenderGraphResourceTransition transition;
};

struct ResolveImageAttachment {
    RenderGraphResource image;
    vk::ResolveModeFlagBits resolve_mode{ vk::ResolveModeFlagBits::eAverage };
};

struct RenderingAttachment {
    RenderGraphResource image;
    std::optional<ResolveImageAttachment> resolve_image;
    vk::AttachmentLoadOp load_op{ vk::AttachmentLoadOp::eClear };
    vk::AttachmentStoreOp store_op{ vk::AttachmentStoreOp::eStore };
    vk::ClearValue clear_value{ vk::ClearValue(vk::ClearColorValue(1.0f, 0.0f, 1.0f, 1.0f)) };
};

class RenderGraph;

struct RenderGraphRenderingAttachment {
    std::vector<RenderingAttachment> color;
    std::optional<RenderingAttachment> depth;
    std::string name;
};

class RenderGraphBuilder {
    friend RenderGraph;

public:
    explicit RenderGraphBuilder(RenderGraph& render_graph);

    void read(const RenderGraphResource resource, const ImageTransition& transition) {
        m_textures.emplace_back(
                resource, RenderGraphResourceTransition{ .transition = transition, .access_type = AccessType::Read });
    }

    auto write(RenderGraphResource resource, const ImageTransition& transition) -> RenderGraphResource {
        m_textures.emplace_back(
                resource, RenderGraphResourceTransition{ .transition = transition, .access_type = AccessType::Write });
        return resource;
    }

    [[nodiscard]] auto createTexture(std::string_view texture_name, TextureCreateInfo texture_create_info) const
            -> RenderGraphResource;

    auto declareRenderPass(std::string_view target_name, const RenderingAttachment& rendering_attachment) -> void;

private:
    RenderGraph& m_render_graph;
    std::vector<RenderGraphImageResource> m_textures;
    std::optional<RenderGraphRenderingAttachment> m_rendering_attachment;
};

struct RenderGraphTransientTarget {
    TextureCreateInfo create_info;
    std::string name;
};

template <typename T>
concept PersistentTargetImpl = requires(T pt, const ImageTransition& image_transition) {
    { pt.getImage() } noexcept -> std::same_as<vk::Image>;
    { pt.getImageView() } noexcept -> std::same_as<vk::ImageView>;
    { pt.getImageMemoryBarrier(image_transition) } noexcept -> std::same_as<vk::ImageMemoryBarrier2>;
    { pt.getResolution() } noexcept -> std::same_as<vk::Extent2D>;
};

class PersistentTarget {
    struct Ptr {
        virtual ~Ptr() = default;
        [[nodiscard]] virtual auto getImage() const noexcept -> vk::Image = 0;
        [[nodiscard]] virtual auto getImageView() const noexcept -> vk::ImageView = 0;
        [[nodiscard]] virtual auto getImageMemoryBarrier(const ImageTransition& transition) const noexcept
                -> vk::ImageMemoryBarrier2 = 0;
        [[nodiscard]] virtual auto getResolution() const noexcept -> vk::Extent2D = 0;
    };

    template <PersistentTargetImpl T>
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
    explicit PersistentTarget(PersistentTargetImpl auto& t) : m_t(std::make_unique<Impl<std::remove_reference_t<decltype(t)>>>(t)) {}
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

struct RenderGraphPersistentTarget {
    PersistentTarget target;
    std::string name;
};

using RenderGraphTexture = std::variant<RenderGraphPersistentTarget, RenderGraphTransientTarget>;

struct RenderGraphContext {
    std::uint32_t frame_index;
    std::function<TextureData(RenderGraphResource)> getTexture;
    std::span<const GpuStaticMesh> meshes;
};

using ExecuteFunction = std::function<void(const RenderGraphContext&, vk::CommandBuffer)>;
using SetupFunction = std::function<ExecuteFunction(RenderGraphBuilder&)>;

class RenderGraph {

    struct Pass {
        SetupFunction setup;
        std::string name;
    };


    struct ImageGraphTransition {
        RenderGraphResource resource;
        ImageTransition from;
        ImageTransition to;
    };

    struct ExecutePass {
        ExecuteFunction exec;
        std::vector<ImageGraphTransition> transitions;
    };

    struct TouchType {
        std::uint32_t pass_index;
        AccessType access_type;
    };

    struct ResourceLifetime {
        std::uint32_t first{ reinterpret_cast<std::uint32_t>(std::numeric_limits<std::uint32_t>::max) };
        std::uint32_t last{ 0 };
    };

public:
    explicit RenderGraph(TextureManager& texture_manager);

    void addPass(std::string pass_name, SetupFunction setup) {
        m_passes.emplace_back(std::move(setup), std::move(pass_name));
    }

    [[nodiscard]] auto addTextureResource(const std::string_view texture_name, PersistentTargetImpl auto& resource)
        -> RenderGraphResource {
        return getResourceIfExist(texture_name)
                .or_else([&](auto) -> std::expected<RenderGraphResource, std::monostate> {
                    m_resources.emplace_back(
                            RenderGraphPersistentTarget{ .target = PersistentTarget(resource), .name = std::string(texture_name) });
                    m_resources_transition.emplace_back();
                    return RenderGraphResource{ .id = static_cast<std::uint32_t>(m_resources.size() - 1) };
                })
                .value();
    }

    [[nodiscard]] auto addTextureResource(std::string_view texture_name, TextureCreateInfo texture_create_info)
            -> RenderGraphResource;

    void compile();

    void execute(vk::CommandBuffer command_buffer, std::uint32_t frame_index, std::span<const GpuStaticMesh> meshes,
                 vk::Extent2D viewport_size);

private:
    [[nodiscard]] auto getResourceIfExist(std::string_view texture_name)
            -> std::expected<RenderGraphResource, std::monostate>;

    void setupPasses();

    [[nodiscard]] auto buildAdjacencyList() const -> std::vector<std::vector<int>>;
    void topologicalSort(const std::vector<std::vector<int>>& adjacency_list);
    [[nodiscard]] auto recordResourcesTouches() const -> std::vector<std::vector<TouchType>>;
    [[nodiscard]] auto computeResourceLifetime(const std::vector<std::vector<TouchType>>& touches_list) const
            -> std::vector<ResourceLifetime>;
    // [[nodiscard]] auto cullPasses(const std::vector<std::vector<TouchType>>& touches_list) const -> std::vector<bool>;

private:
    std::vector<Pass> m_passes;
    std::vector<RenderGraphBuilder> m_setup_passes;

    std::vector<ExecutePass> m_execute_passes;

    std::vector<RenderGraphTexture> m_resources;
    std::vector<RenderGraphResourceTransition> m_resources_transition;

    std::vector<std::uint32_t> m_sorted_passes;

    TextureManager& m_texture_manager;
};

}// namespace th
