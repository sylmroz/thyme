import std;
import glm;
import imgui;
import vulkan;
import vk_mem_alloc;

import th.core.logger;
import th.core.application;

import th.scene.model;
import th.scene.camera;
import th.scene.texture_data;

import th.platform.window;
import th.platform.glfw.glfw_window;

import th.render_system.driver;
import th.render_system.render_graph;
import th.render_system.passes;
import th.render_system.vulkan;
import th.render_system.renderer;

import th.gui;

class SceneView {
public:
    SceneView(th::ImageMemoryImageView2 image_view, vk::Extent2D resolution)
        : m_image(std::move(image_view)), m_resolution(std::move(resolution)) {
        m_set = imGuiAddTexture(getImageView(), vk::ImageLayout::eShaderReadOnlyOptimal);
    }
    [[nodiscard]] auto getResolution() const noexcept -> vk::Extent2D {
        return m_resolution;
    }

    [[nodiscard]] auto getImage() const noexcept -> vk::Image {
        return m_image.image;
    }

    [[nodiscard]] auto getImageView() const noexcept -> vk::ImageView {
        return m_image.image_view;
    }

    [[nodiscard]] auto getDescriptorSet() const noexcept -> vk::DescriptorSet {
        return m_set;
    }

private:
    th::ImageMemoryImageView2 m_image;
    vk::Extent2D m_resolution;
    vk::DescriptorSet m_set;
};

class ThymeApp: public th::WindowedApplication {
public:
    ThymeApp(const th::WindowedApplicationInitInfo& windowed_application_init_info, th::Logger& logger)
        : th::WindowedApplication(windowed_application_init_info, logger),
          m_uniform_buffer(m_renderer.createUniformBuffer<glm::mat4>(m_allocator)),
          m_my_pass(m_physical_devices.current(),
                    m_logical_device,
                    m_swapchain.getFormat(),
                    m_uniform_buffer.getDescriptorBufferInfos(),
                    logger),
          m_camera(th::FpsCameraViewArguments{ .position = glm::vec3(0.0f, 0.0f, 2.0f) },
                   th::PerspectiveCameraArguments{ .fov = 45.0f,
                                                   .znear = 0.1f,
                                                   .zfar = 100.0f,
                                                   .aspect_ratio = 1280.0f / 720.0f }),
          m_camera_controller(std::ref(m_camera), m_window_events_handlers) {}

    void update(const float dt, th::RenderGraph& render_graph) override {
        m_camera_controller.update(dt);
        m_camera.setResolution(m_window.getFrameBufferSize());
        m_uniform_buffer.update(m_camera.getViewProjectionMatrix());

        const auto [width, height] = [&] {
            if (m_viewport_size.x != 0 && m_viewport_size.y != 0) {
                return vk::Extent2D{ .width = static_cast<std::uint32_t>(m_viewport_size.x),
                                     .height = static_cast<std::uint32_t>(m_viewport_size.y) };
            }
            return m_swapchain.getResolution();
        }();
        constexpr auto usage = vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst
                               | vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eStorage
                               | vk::ImageUsageFlagBits::eSampled;
        const auto resource = render_graph.addTextureResource(
                "new_resource",
                th::TextureCreateInfo{ .extent = vk::Extent3D{ .width = width, .height = height, .depth = 1u },
                                       .format = m_swapchain.getFormat(),
                                       .usage = usage,
                                       .aspect_flags = vk::ImageAspectFlagBits::eColor,
                                       .msaa = vk::SampleCountFlagBits::e1,
                                       .tiling = vk::ImageTiling::eOptimal,
                                       .mip_levels = 1u });
        m_my_pass.setup(render_graph, resource);
        const auto swapchain_resource = render_graph.addTextureResource("swapchain", m_swapchain);
        /*if (!m_scene_view.has_value()) {
            th::copyTextureToTexturePass("textureToSwapChain", render_graph, resource, swapchain_resource);
        }*/

        render_graph.addPass("imgui", [&](th::RenderGraphBuilder& builder) -> th::RenderPass {
            builder.read(resource, th::ImageTransition{ .layout = vk::ImageLayout::eShaderReadOnlyOptimal });
            builder.write(swapchain_resource,
                          th::ImageTransition{ .layout = vk::ImageLayout::eColorAttachmentOptimal,
                                               .access_flag_bits = vk::AccessFlagBits2::eColorAttachmentWrite });
            return th::RenderPass(
                    [=]([[maybe_unused]] const th::RenderGraphContext& context,
                        const vk::CommandBuffer command_buffer) -> void {
                        renderUI(resource, context);
                        m_vulkan_imgui.render(command_buffer);
                    },
                    th::RenderGraphRenderingAttachment{ .color = { th::RenderingAttachment{
                                                                .image = swapchain_resource,
                                                                .load_op = vk::AttachmentLoadOp::eClear,
                                                        } } });
        });
    }

    void renderUI(const th::RenderGraphTextureId scene_texture_id, const th::RenderGraphContext& context) {
        m_dock_space_id = ImGui::GetID("DockSpace");
        ImGui::DockSpaceOverViewport(m_dock_space_id, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
        ImGui::Begin("Viewport");
        const auto available_size = ImGui::GetContentRegionAvail();
        if (available_size.x != m_viewport_size.x || available_size.y != m_viewport_size.y) {
            // put data to deletion queue. But how to make it??
        }
        m_viewport_size = available_size;
        const auto& scene_texture = context.getTexture(scene_texture_id);
        const auto descriptor_set = imGuiAddTexture(scene_texture.image_view, vk::ImageLayout::eShaderReadOnlyOptimal);
        ImGui::Image(ImTextureRef(descriptor_set),
                     { static_cast<float>(scene_texture.texture_data.extent.width),
                       static_cast<float>(scene_texture.texture_data.extent.height) });

        ImGui::End();
    }
    ~ThymeApp() override = default;

private:
    th::UniformBuffer<glm::mat4> m_uniform_buffer;
    th::MyPass m_my_pass;
    th::FpsCamera m_camera;
    th::CameraController m_camera_controller;
    ImGuiID m_dock_space_id;
    std::optional<SceneView> m_scene_view;
    ImVec2 m_viewport_size{};
};

auto main() -> int {
    auto thyme_api_logger = th::Logger(th::LogLevel::debug, "ThymeApi");
    auto app = ThymeApp(
            th::WindowedApplicationInitInfo{
                    .window_config = th::WindowConfig{ .width = 1280, .height = 720, .name = "Thyme app" } },
            thyme_api_logger);
    app.run();
    return 0;
}