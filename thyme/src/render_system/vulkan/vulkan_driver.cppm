export module th.render_system.vulkan:driver;

import std.compat;
import vulkan;

import th.render_system.driver;


namespace th {

export class VulkanDriver : public Driver {
public:
    void pipelineBarrier2(const vk::CommandBuffer command_buffer, vk::DependencyInfo dependency_info) const override {
        command_buffer.pipelineBarrier2(std::move(dependency_info));
    }

    void beginRendering(const vk::CommandBuffer command_buffer, vk::RenderingInfo info) const override {
        command_buffer.beginRendering(std::move(info));
    }

    void endRendering(const vk::CommandBuffer command_buffer) const override {
        command_buffer.endRendering();
    }
};

}
