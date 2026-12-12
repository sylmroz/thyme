export module th.render_system.render_graph:rendering_attachment;

import std.compat;

import vulkan;

import th.render_system.viewport;

import :resource;

namespace th {

export struct ResolveImageAttachment {
    RenderGraphTextureId image;
    vk::ResolveModeFlagBits resolve_mode{ vk::ResolveModeFlagBits::eAverage };
};

export struct RenderingAttachment {
    RenderGraphTextureId image;
    std::optional<ResolveImageAttachment> resolve_image;
    vk::AttachmentLoadOp load_op{ vk::AttachmentLoadOp::eClear };
    vk::AttachmentStoreOp store_op{ vk::AttachmentStoreOp::eStore };
    vk::ClearValue clear_value{ vk::ClearValue(vk::ClearColorValue(1.0f, 0.0f, 1.0f, 1.0f)) };
};

export struct RenderGraphRenderingAttachment {
    std::vector<RenderingAttachment> color;
    std::optional<RenderingAttachment> depth;
    Viewport viewport;
    std::string name;
};

}
