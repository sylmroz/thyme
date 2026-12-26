export module th.render_system.render_graph;

export import :rendering_attachment;
export import :resource;
export import :node;

import std;

import th.render_system.driver;
import th.render_system.texture_manager;
import th.render_system.vulkan;

export namespace th {

enum struct AccessType {
    Read,
    Write
};

struct RenderGraphImageTransition {
    ImageTransition transition;
    AccessType access_type;
};


struct RenderGraphImageResource {
    RenderGraphTextureId resource;
    RenderGraphImageTransition transition;
};

class RenderGraph;

class RenderGraphBuilder {
    friend RenderGraph;

public:
    explicit RenderGraphBuilder(RenderGraph& render_graph);

    void read(const RenderGraphTextureId resource, const ImageTransition& transition) {
        m_textures.emplace_back(
                resource, RenderGraphImageTransition{ .transition = transition, .access_type = AccessType::Read });
    }

    void write(RenderGraphTextureId resource, const ImageTransition& transition) {
        m_textures.emplace_back(
                resource, RenderGraphImageTransition{ .transition = transition, .access_type = AccessType::Write });
    }

    [[nodiscard]] auto createTexture(std::string_view texture_name, TextureCreateInfo texture_create_info) const
            -> RenderGraphTextureId;

    auto declareRenderPass(std::string_view target_name, RenderingAttachment color) -> void;
    auto declareRenderPass(std::string_view target_name, RenderingAttachment color, RenderingAttachment depth) -> void;
    auto declareRenderPass(RenderGraphRenderingAttachment rendering_attachment) -> void;

    void hasSideEffect() {
        m_has_side_effect = true;
    }

private:
    bool m_has_side_effect{ false };
    RenderGraph& m_render_graph;
    std::vector<RenderGraphImageResource> m_textures;
    std::optional<RenderGraphRenderingAttachment> m_rendering_attachment;
};

// using ExecuteFunction = std::function<void(const RenderGraphContext&, vk::CommandBuffer)>;
using SetupFunction = std::function<Pass(RenderGraphBuilder&)>;

class RenderGraph {
    struct ImageGraphTransition {
        RenderGraphTextureId resource;
        ImageTransition from;
        ImageTransition to;
    };

    struct RenderGraphPass {
        PassWrapper exec;
        std::vector<ImageGraphTransition> transitions;
        std::string name;
    };

    struct TouchType {
        std::uint32_t pass_index;
        AccessType access_type;
    };

    constexpr static auto max_uint32 = std::numeric_limits<std::uint32_t>::max();
    struct ResourceLifetime {
        std::uint32_t first{ max_uint32 };
        std::uint32_t last{ 0 };
    };

public:
    struct TextureStorageInterface {
        std::function<TextureData(const std::string&, const TextureCreateInfo&)> get_or_create_texture;
    };
    explicit RenderGraph(TextureStorageInterface texture_storage);

    void addPass(std::string pass_name, const SetupFunction& setup);

    [[nodiscard]] auto addTextureResource(const std::string_view name, PersistentTextureInterface auto& texture)
            -> RenderGraphTextureId {
        return getOrCreateTexture(
                RenderGraphTexture{ .texture = PersistentTexture(texture), .name = std::string(name) });
    }

    [[nodiscard]] auto addTextureResource(std::string_view name, TextureCreateInfo texture) -> RenderGraphTextureId;

    void compile();

    void execute(const Driver& driver, vk::CommandBuffer command_buffer, std::uint32_t frame_index,
                 std::span<const GpuStaticMesh> meshes, vk::Extent2D viewport_size);

private:
    [[nodiscard]] auto getOrCreateTexture(RenderGraphTexture texture) -> RenderGraphTextureId;

    [[nodiscard]] auto buildAdjacencyList() const -> std::vector<std::vector<std::uint32_t>>;
    [[nodiscard]] auto topologicalSort(const std::vector<std::vector<std::uint32_t>>& adjacency_list)
            -> std::vector<std::uint32_t>;
    [[nodiscard]] auto recordResourcesTouches() const -> std::vector<std::vector<TouchType>>;
    [[nodiscard]] auto computeResourceLifetime(const std::vector<std::vector<TouchType>>& touches_list) const
            -> std::vector<ResourceLifetime>;
    // [[nodiscard]] auto cullPasses(const std::vector<std::vector<TouchType>>& touches_list) const -> std::vector<bool>;

    [[nodiscard]] auto createContext(uint32_t frame_index, std::span<const GpuStaticMesh> meshes) const
            -> RenderGraphContext;

    void flushBarriers(const Driver& driver, vk::CommandBuffer command_buffer,
                       std::span<const ImageGraphTransition> transitions,
                       const RenderGraphContext& render_graph_context);

private:
    std::vector<Pass> m_passes;
    std::vector<RenderGraphBuilder> m_setup_passes;

    std::vector<RenderGraphPass> m_execute_passes;

    std::vector<RenderGraphTexture> m_textures;

    std::vector<RenderGraphImageTransition> m_last_texture_transition;

    std::vector<std::uint32_t> m_sorted_passes;

    TextureStorageInterface m_texture_storage;
};


}// namespace th
