#include <boost/ut.hpp>

import vulkan;

import th.render_system.driver;
import th.render_system.render_graph;
import th.render_system.texture_manager;
import th.render_system.vulkan;

auto main() -> int {
    using namespace th;
    using namespace boost::ut;
    using namespace boost::ut::bdd;

    struct MockDriver: Driver {
        void pipelineBarrier2(vk::CommandBuffer, vk::DependencyInfo) const override {}
        void beginRendering(vk::CommandBuffer, vk::RenderingInfo) const override {}
        void endRendering(vk::CommandBuffer) const override {}
    };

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
        scenario("render pass are sorted") = [&] -> void {
            given("Initialized render graph, textures, and passes - passes initialized in linear order") = [] -> void {
                RenderGraph render_graph({ .get_or_create_texture = [](auto, auto) -> TextureData {
                    return {};
                } });

                const auto t1 = render_graph.addTextureResource("texture1", TextureCreateInfo{});
                const auto t2 = render_graph.addTextureResource("texture2", TextureCreateInfo{});
                const auto t3 = render_graph.addTextureResource("texture3", TextureCreateInfo{});
                const auto t4 = render_graph.addTextureResource("texture4", TextureCreateInfo{});
                const auto t5 = render_graph.addTextureResource("texture5", TextureCreateInfo{});

                static std::uint32_t pass_execution_order{ 0 };

                render_graph.addPass("pass1", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.write(t1, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 0);
                        ++pass_execution_order;
                    };
                });
                render_graph.addPass("pass2", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.read(t1, {});
                    builder.write(t2, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 1);
                        ++pass_execution_order;
                    };
                });
                render_graph.addPass("pass3", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.read(t1, {});
                    builder.read(t2, {});
                    builder.write(t3, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 2);
                        ++pass_execution_order;
                    };
                });
                render_graph.addPass("pass4", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.read(t3, {});
                    builder.write(t4, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 3);
                        ++pass_execution_order;
                    };
                });
                render_graph.addPass("pass5", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.read(t4, {});
                    builder.write(t5, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 4);
                        ++pass_execution_order;
                    };
                });
                then("it should execute in correct order") = [&] -> void {
                    render_graph.compile();
                    render_graph.execute(MockDriver(), vk::CommandBuffer{}, 0, {}, {});
                };
            };

            given("Initialized render graph, textures, and passes - passes initialized in random order") = [] -> void {
                RenderGraph render_graph({ .get_or_create_texture = [](auto, auto) -> TextureData {
                    return {};
                } });

                const auto t1 = render_graph.addTextureResource("texture1", TextureCreateInfo{});
                const auto t2 = render_graph.addTextureResource("texture2", TextureCreateInfo{});
                const auto t3 = render_graph.addTextureResource("texture3", TextureCreateInfo{});
                const auto t4 = render_graph.addTextureResource("texture4", TextureCreateInfo{});
                const auto t5 = render_graph.addTextureResource("texture5", TextureCreateInfo{});

                static std::uint32_t pass_execution_order{ 0 };

                render_graph.addPass("pass2", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.read(t1, {});
                    builder.write(t2, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 1);
                        ++pass_execution_order;
                    };
                });
                render_graph.addPass("pass1", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.write(t1, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 0);
                        ++pass_execution_order;
                    };
                });
                render_graph.addPass("pass4", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.read(t3, {});
                    builder.write(t4, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 3);
                        ++pass_execution_order;
                    };
                });
                render_graph.addPass("pass5", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.read(t4, {});
                    builder.write(t5, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 4);
                        ++pass_execution_order;
                    };
                });
                render_graph.addPass("pass3", [&](RenderGraphBuilder& builder) -> ExecuteFunction {
                    builder.read(t1, {});
                    builder.read(t2, {});
                    builder.write(t3, {});
                    return [&](const RenderGraphContext&, vk::CommandBuffer) -> void {
                        expect(pass_execution_order == 2);
                        ++pass_execution_order;
                    };
                });
                then("it should execute in correct order") = [&] -> void {
                    render_graph.compile();
                    render_graph.execute(MockDriver(), vk::CommandBuffer{}, 0, {}, {});
                };
            };
        };
    };
    return 0;
}