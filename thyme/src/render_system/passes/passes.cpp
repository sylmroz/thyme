module;

module th.render_system.passes;

namespace th {

void copyTextureToTexturePass(std::string name, RenderGraph& render_graph, RenderGraphTextureId from,
                              RenderGraphTextureId to) {
    render_graph.addPass(std::move(name), [from, to](RenderGraphBuilder& builder) -> Pass {
        builder.read(from,
                     ImageTransition{ .layout = vk::ImageLayout::eTransferSrcOptimal,
                                      .pipeline_stage = vk::PipelineStageFlagBits2::eAllCommands,
                                      .access_flag_bits = vk::AccessFlagBits2::eTransferRead });
        builder.write(to,
                      ImageTransition{
                              .layout = vk::ImageLayout::eTransferDstOptimal,
                              .pipeline_stage = vk::PipelineStageFlagBits2::eAllCommands,
                              .access_flag_bits = vk::AccessFlagBits2::eTransferWrite,
                      });
        return ExecutePass([=](const RenderGraphContext& context, const vk::CommandBuffer command_buffer) -> void {
            const auto from_texture_data = context.getTexture(from);
            const auto to_texture_data = context.getTexture(to);
            if (from_texture_data.texture_data.extent != to_texture_data.texture_data.extent) {
                // TODO! Format extent
                // throw std::runtime_error(std::format("Cannot copy image if resolutions are different! Src: {}, Dst: {}", from_resolution, to_resolution));
            }
            copyImage(command_buffer,
                      from_texture_data.image,
                      from_texture_data.texture_data.extent,
                      to_texture_data.image);
        });
    });
}
}// namespace th