#include <boost/ut.hpp>

import vulkan;

import th.render_system.driver;
import th.render_system.render_graph;
import th.render_system.texture_manager;
import th.render_system.vulkan;

namespace {
struct MockDriver: th::Driver {
    void pipelineBarrier2(vk::CommandBuffer, vk::DependencyInfo) const override {}
    void beginRendering(vk::CommandBuffer, vk::RenderingInfo) const override {}
    void endRendering(vk::CommandBuffer) const override {}
};
}// namespace

auto main() -> int {
    using namespace th;

    using namespace boost::ut;
    using namespace boost::ut::bdd;
    feature("render graph") = [] -> void {
        scenario("basic initialization") = [] -> void {
            given("Initialized render graph") = [] -> void {
                RenderGraph render_graph({ .get_or_create_texture = [](auto, auto) -> TextureData {
                    return {};
                } });
                when("the resource and pass has been added") = [&] -> void {
                    const auto first_resource =
                            render_graph.addTextureResource("first_texture", RenderGraphTransientTexture{});
                    static std::uint32_t counter{ 0 };
                    render_graph.addPass("first pass",
                                         [first_resource](RenderGraphBuilder& builder) -> ExecuteFunction {
                                             builder.write(first_resource, ImageTransition{});
                                             return [](const RenderGraphContext&, vk::CommandBuffer) -> void {
                                                 ++counter;
                                             };
                                         });
                    then("it should compile") = [&] -> void {
                        render_graph.compile();
                        render_graph.execute(MockDriver(), vk::CommandBuffer{}, 0, {}, {});
                        expect(counter == 1);
                    };
                };
            };
        };
    };
    return 0;
}