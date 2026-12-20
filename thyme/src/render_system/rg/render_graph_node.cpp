module;
module th.render_system.render_graph;

namespace th {

void RenderPass::execute(const RenderGraphContext& context,
                         const vk::CommandBuffer command_buffer,
                         const Driver& driver) const {
    vk::Extent2D total_resolution{};
    const auto color_attachments =
            m_render_graph_rendering_attachment.color
            | std::views::transform([&](const RenderingAttachment& attachment) {
                  const auto texture = context.getTexture(attachment.image);
                  total_resolution.width = std::max(total_resolution.width, texture.texture_data.extent.width);
                  total_resolution.height = std::max(total_resolution.height, texture.texture_data.extent.height);
                  if (attachment.resolve_image.has_value()) {
                      const auto resolve_image_view =
                              context.getTexture(attachment.resolve_image.value().image).image_view;
                      return vk::RenderingAttachmentInfo{
                          .imageView = texture.image_view,
                          .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                          .resolveMode = attachment.resolve_image.value().resolve_mode,
                          .resolveImageView = resolve_image_view,
                          .resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                          .loadOp = attachment.load_op,
                          .storeOp = attachment.store_op,
                          .clearValue = attachment.clear_value,
                      };
                  }

                  return vk::RenderingAttachmentInfo{
                      .imageView = texture.image_view,
                      .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                      .resolveMode = vk::ResolveModeFlagBits::eNone,
                      .loadOp = attachment.load_op,
                      .storeOp = attachment.store_op,
                      .clearValue = attachment.clear_value,
                  };
              })
            | std::ranges::to<std::vector<vk::RenderingAttachmentInfo>>();

    const auto [left, bottom, width, height] = m_render_graph_rendering_attachment.viewport;
    if (width == 0 || height == 0) {
        driver.beginRendering(command_buffer,
                              vk::RenderingInfo{
                                      .renderArea = vk::Rect2D{ .offset = vk::Offset2D{ .x = 0, .y = 0 },
                                                                .extent = total_resolution },
                                      .layerCount = 1,
                                      .viewMask = 0,
                                      .colorAttachmentCount = static_cast<std::uint32_t>(color_attachments.size()),
                                      .pColorAttachments = color_attachments.data(),
                              });
    } else {
        driver.beginRendering(
                command_buffer,
                vk::RenderingInfo{
                        .renderArea = vk::Rect2D{ .offset = vk::Offset2D{ .x = left, .y = bottom },
                                                  .extent = vk::Extent2D{ .width = width, .height = height } },
                        .layerCount = 1,
                        .viewMask = 0,
                        .colorAttachmentCount = static_cast<std::uint32_t>(color_attachments.size()),
                        .pColorAttachments = color_attachments.data(),
                });
    }
    m_execute_function(context, command_buffer);
    driver.endRendering(command_buffer);
}
}// namespace th