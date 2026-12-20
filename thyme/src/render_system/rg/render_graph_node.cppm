export module th.render_system.render_graph:node;

import std;
import vulkan;

import :rendering_attachment;

import th.render_system.driver;
import th.render_system.texture_manager;

namespace th {

export struct RenderGraphContext {
    std::uint32_t frame_index;
    std::function<TextureData(RenderGraphTextureId)> getTexture;
    std::span<const GpuStaticMesh> meshes;
};

export using ExecuteFunction = std::function<void(const RenderGraphContext&, vk::CommandBuffer)>;

export class ExecutePass {
public:
    explicit ExecutePass(ExecuteFunction execute_function) : m_execute_function(std::move(execute_function)) {}
    void execute(const RenderGraphContext& context, const vk::CommandBuffer command_buffer, const Driver&) const {
        m_execute_function(context, command_buffer);
    }

private:
    ExecuteFunction m_execute_function;
};

export class RenderPass {
public:
    RenderPass(ExecuteFunction execute_function, RenderGraphRenderingAttachment render_graph_rendering_attachment)
        : m_execute_function(std::move(execute_function)),
          m_render_graph_rendering_attachment(std::move(render_graph_rendering_attachment)) {}
    void execute(const RenderGraphContext& context, const vk::CommandBuffer command_buffer, const Driver& driver) const;

private:
    ExecuteFunction m_execute_function;
    RenderGraphRenderingAttachment m_render_graph_rendering_attachment;
};

export using Pass = std::variant<ExecutePass, RenderPass>;

export class PassWrapper {
public:
    explicit PassWrapper(Pass pass) : m_pass(std::move(pass)) {}
    void execute(const RenderGraphContext& context, const vk::CommandBuffer command_buffer,
                 const Driver& driver) const {
        std::visit(
                [&](auto& pass) {
                    pass.execute(context, command_buffer, driver);
                },
                m_pass);
    }

private:
    Pass m_pass;
};

}// namespace th
