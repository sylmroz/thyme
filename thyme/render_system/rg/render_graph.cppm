export module th.render_system.render_graph;

export import :rendering_attachment;
export import :resource;

import std;

import th.render_system.vulkan;

import th.render_system.texture_manager;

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

struct RenderGraphContext {
    std::uint32_t frame_index;
    std::function<TextureData(RenderGraphTextureId)> getTexture;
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
        RenderGraphTextureId resource;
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

    [[nodiscard]] auto addTextureResource(const std::string_view name, PersistentTextureInterface auto& texture)
            -> RenderGraphTextureId {
        return getOrCreateTexture(
                RenderGraphPersistentTexture{ .texture = PersistentTexture(texture), .name = std::string(name) });
    }

    [[nodiscard]] auto addTextureResource(std::string_view name, TextureCreateInfo texture) -> RenderGraphTextureId;

    void compile();

    void execute(vk::CommandBuffer command_buffer, std::uint32_t frame_index, std::span<const GpuStaticMesh> meshes,
                 vk::Extent2D viewport_size);

private:
    [[nodiscard]] auto getOrCreateTexture(RenderGraphTexture texture) -> RenderGraphTextureId;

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

    std::vector<RenderGraphTexture> m_textures;
    std::vector<RenderGraphImageTransition> m_last_texture_transition;

    std::vector<std::uint32_t> m_sorted_passes;

    TextureManager& m_texture_manager;
};


}// namespace th
