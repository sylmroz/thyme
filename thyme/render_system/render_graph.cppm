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

class RenderGraphBuilder {
public:
    void read(const RenderGraphResource resource, const ImageTransition& transition) {
        m_textures.emplace_back(
                resource, RenderGraphResourceTransition{ .transition = transition, .access_type = AccessType::Read });
    }

    auto write(RenderGraphResource resource, const ImageTransition& transition) -> RenderGraphResource {
        m_textures.emplace_back(
                resource, RenderGraphResourceTransition{ .transition = transition, .access_type = AccessType::Write });
        return resource;
    }

    [[nodiscard]] auto getTextures() const -> std::span<const RenderGraphImageResource> {
        return m_textures;
    }

private:
    std::vector<RenderGraphImageResource> m_textures;
};

struct RenderGraphTransientTarget {
    TextureCreateInfo create_info;
    std::string name;
};

struct RenderGraphPersistentTarget {
    RenderTarget& target;
    std::string name;
};

using RenderGraphTarget = std::variant<RenderGraphPersistentTarget, RenderGraphTransientTarget>;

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

    [[nodiscard]] auto addTextureResource(std::string_view texture_name, RenderTarget& resource) -> RenderGraphResource;

    [[nodiscard]] auto addTextureResource(std::string_view texture_name, TextureCreateInfo texture_create_info)
            -> RenderGraphResource;

    void compile();

    void execute(vk::CommandBuffer command_buffer, std::uint32_t frame_index, std::span<const GpuStaticMesh> meshes);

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

    std::unordered_map<std::string, RenderTarget*> m_textures;

    std::vector<RenderGraphTarget> m_resources;
    std::vector<RenderGraphResourceTransition> m_resources_transition;

    std::vector<std::uint32_t> m_sorted_passes;

    TextureManager& m_texture_manager;
};

}// namespace th
