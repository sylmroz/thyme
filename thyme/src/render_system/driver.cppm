export module th.render_system.driver;

import vulkan;

namespace th {

export struct Driver {
    virtual ~Driver() = default;
    virtual void pipelineBarrier2(vk::CommandBuffer, vk::DependencyInfo) const = 0;
    virtual void beginRendering(vk::CommandBuffer, vk::RenderingInfo) const = 0;
    virtual void endRendering(vk::CommandBuffer) const = 0;

};

}
