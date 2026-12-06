module;

module th.render_system.render_graph;

import std;

import th.core.utils;

th::RenderGraphBuilder::RenderGraphBuilder(RenderGraph& render_graph) : m_render_graph(render_graph) {}

auto th::RenderGraphBuilder::createTexture(std::string_view texture_name, TextureCreateInfo texture_create_info) const
        -> RenderGraphResource {
    return m_render_graph.addTextureResource(std::move(texture_name), std::move(texture_create_info));
}

auto th::RenderGraphBuilder::declareRenderPass(const std::string_view target_name,
                                               const RenderingAttachment& rendering_attachment) -> void {
    m_rendering_attachment = RenderGraphRenderingAttachment{ .color = {rendering_attachment},
                                                             .name = std::string(target_name) };
}

th::RenderGraph::RenderGraph(TextureManager& texture_manager) : m_texture_manager(texture_manager) {}

auto th::RenderGraph::addTextureResource(const std::string_view texture_name, RenderTarget& resource)
        -> RenderGraphResource {
    return getResourceIfExist(texture_name)
            .or_else([&](auto) -> std::expected<RenderGraphResource, std::monostate> {
                m_resources.emplace_back(
                        RenderGraphPersistentTarget{ .target = resource, .name = std::string(texture_name) });
                m_resources_transition.emplace_back();
                return RenderGraphResource{ .id = static_cast<std::uint32_t>(m_resources.size() - 1) };
            })
            .value();
}

auto th::RenderGraph::addTextureResource(const std::string_view texture_name, TextureCreateInfo texture_create_info)
        -> RenderGraphResource {
    return getResourceIfExist(texture_name)
            .or_else([&](auto) -> std::expected<RenderGraphResource, std::monostate> {
                m_resources.emplace_back(RenderGraphTransientTarget{ .create_info = std::move(texture_create_info),
                                                                     .name = std::string(texture_name) });
                m_resources_transition.emplace_back();
                return RenderGraphResource{ .id = static_cast<std::uint32_t>(m_resources.size() - 1) };
            })
            .value();
}

void th::RenderGraph::compile() {

    // first lets make setup functions and build
    setupPasses();
    const auto adjacency_list = buildAdjacencyList();
    const auto touches = recordResourcesTouches();
    const auto resource_lifetime = computeResourceLifetime(touches);

    topologicalSort(adjacency_list);
    for (const auto index : m_sorted_passes) {

        auto& render_graph_builder = m_setup_passes[index];
        auto& transitions = m_execute_passes[index].transitions;


        for (auto& [handle, transition] : render_graph_builder.m_textures) {
            auto& last_transition_state = m_resources_transition[handle.id];
            // That's a good question. If both access are read, there is no need in transition, right?
            /*const auto schedule_transition =
                    last_transition_state.transition.layout != transition.transition.layout
                    || last_transition_state.transition.access_flag_bits != transition.transition.access_flag_bits
                    || last_transition_state.transition.pipeline_stage != transition.transition.pipeline_stage
                    || last_transition_state.transition.pipeline_stage != transition.transition.pipeline_stage;*/
            const auto schedule_transition =
                    last_transition_state.access_type == AccessType::Read && transition.access_type == AccessType::Read;
            if (!schedule_transition) {
                transitions.push_back(ImageGraphTransition{
                        .resource = handle, .from = last_transition_state.transition, .to = transition.transition });
            }
            last_transition_state = transition;
        }
    }
}

void th::RenderGraph::execute(const vk::CommandBuffer command_buffer,
                              const std::uint32_t frame_index,
                              const std::span<const GpuStaticMesh>
                                      meshes, vk::Extent2D viewport_size) {
    const RenderGraphContext render_graph_context{
        .frame_index = frame_index,
        .getTexture =
                [this](const RenderGraphResource resource) {
                    const auto texture = m_resources[resource.id];
                    return std::visit(
                            Overload{ [this](const RenderGraphPersistentTarget& persistent_target) {
                                         const auto [width, height] = persistent_target.target.getResolution();
                                         return TextureData{
                                             .image = persistent_target.target.getImage(),
                                             .image_view = persistent_target.target.getImageView(),
                                             .texture_data =
                                                     TextureCreateInfo{ .extent = vk::Extent3D(width, height, 1),
                                                                        .aspect_flags = vk::ImageAspectFlagBits::eColor,
                                                                        .mip_levels = 1u },
                                         };
                                     },
                                      [this](const RenderGraphTransientTarget& transient_target) {
                                          return m_texture_manager.createTexture(transient_target.name,
                                                                                 transient_target.create_info);
                                      } },
                            texture);
                },
        .meshes = meshes,
    };

    for (const auto index : m_sorted_passes) {
        auto& [exec, transitions] = m_execute_passes[index];
        DependencyTracker dependency_tracker;
        for (const auto& [resource, from, to] : transitions) {
            const auto image_data = render_graph_context.getTexture(resource);
            ImageLayoutTransitionState state(
                    image_data.image, image_data.texture_data.aspect_flags, image_data.texture_data.mip_levels, from);
            dependency_tracker.addImageBarrier(state.getImageMemoryBarrier(to));
        }
        dependency_tracker.flush(command_buffer);

        if (const auto& rendering_attachment = m_setup_passes[index].m_rendering_attachment;
            rendering_attachment.has_value()) {
            const auto color_attachments =
                    rendering_attachment.value().color
                    | std::views::transform([&](const RenderingAttachment& attachment) {
                          const auto texture = render_graph_context.getTexture(attachment.image);
                          if (attachment.resolve_image.has_value()) {
                              const auto resolve_image_view =
                                      render_graph_context.getTexture(attachment.resolve_image.value().image)
                                              .image_view;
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

            const auto rendering_info = vk::RenderingInfo{
                .renderArea = vk::Rect2D{ .offset = vk::Offset2D{ .x = 0, .y = 0 },
                                          .extent = viewport_size },
                .layerCount = 1,
                .viewMask = 0,
                .colorAttachmentCount = static_cast<std::uint32_t>(color_attachments.size()),
                .pColorAttachments = color_attachments.data(),
            };
            command_buffer.beginRendering(rendering_info);
            exec(render_graph_context, command_buffer);
            command_buffer.endRendering();
        } else {
            exec(render_graph_context, command_buffer);
        }
    }
}

static constexpr auto extractName(auto& value) {
    return std::visit(
            [](auto&& texture) {
                return texture.name;
            },
            value);
}

auto th::RenderGraph::getResourceIfExist(std::string_view texture_name)
        -> std::expected<RenderGraphResource, std::monostate> {
    const auto res = std::ranges::find_if(m_resources, [texture_name](auto&& value) {
        return extractName(value) == texture_name;
    });
    if (res != m_resources.end()) {
        return RenderGraphResource{ .id = static_cast<std::uint32_t>(std::distance(m_resources.begin(), res)) };
    }
    return std::unexpected(std::monostate{});
}

void th::RenderGraph::setupPasses() {
    for ([[maybe_unused]] auto& [setup, pass_name] : m_passes) {
        auto& render_graph_builder = m_setup_passes.emplace_back(*this);
        m_execute_passes.emplace_back(setup(render_graph_builder), std::vector<ImageGraphTransition>{});
    }
}

auto th::RenderGraph::buildAdjacencyList() const -> std::vector<std::vector<int>> {
    std::vector<std::vector<int>> adjacency_list;
    adjacency_list.reserve(m_passes.size());

    for (int node_id{ 0 }; auto& node : m_setup_passes) {
        auto& adjacency_node_dependencies = adjacency_list.emplace_back();
        auto written_resources = node.m_textures | std::views::filter([](const auto& resource) {
                                     return resource.transition.access_type == AccessType::Write;
                                 });
        for (int other_node_id{ 0 }; auto& other_node : m_setup_passes) {
            if (node_id == other_node_id) {
                ++other_node_id;
                continue;
            }
            for (const auto& [resource, transition] : other_node.m_textures | std::views::filter([](const auto& r) {
                                                          return r.transition.access_type == AccessType::Read;
                                                      })) {
                const auto read_id = resource.id;
                if (auto it = std::ranges::find_if(written_resources,
                                                   [read_id](const auto& resource) {
                                                       return resource.resource.id == read_id;
                                                   });
                    it != written_resources.end()) {
                    adjacency_node_dependencies.push_back(other_node_id);
                }
            }
            ++other_node_id;
        }
        ++node_id;
    }
    return adjacency_list;
}

void th::RenderGraph::topologicalSort(const std::vector<std::vector<int>>& adjacency_list) {
    std::vector<int> indegree(adjacency_list.size(), 0);
    for (const auto adj : adjacency_list) {
        for (const auto next : adj) {
            ++indegree[next];
        }
    }

    std::queue<int> q;
    for (int i{ 0 }; i < indegree.size(); i++) {
        if (indegree[i] == 0) {
            q.push(i);
        }
    }

    m_sorted_passes.clear();
    while (!q.empty()) {
        const auto top = q.front();
        q.pop();
        m_sorted_passes.push_back(top);
        for (const auto next : adjacency_list[top]) {
            --indegree[next];
            if (indegree[next] == 0) {
                q.push(next);
            }
        }
    }
}

auto th::RenderGraph::recordResourcesTouches() const -> std::vector<std::vector<TouchType>> {
    std::vector<std::vector<TouchType>> touchList;
    const auto touch =
            [&touchList](const std::uint32_t pass_index, const std::uint32_t rid, const AccessType access_type) {
                if (rid >= touchList.size()) {
                    touchList.resize(rid + 1);
                }
                touchList[rid].emplace_back(pass_index, access_type);
            };
    for (std::uint32_t pass_id{ 0 }; const auto& builder : m_setup_passes) {
        for (const auto& [resource, transition] : builder.m_textures) {
            touch(pass_id, resource.id, transition.access_type);
        }
        ++pass_id;
    }
    return touchList;
}

auto th::RenderGraph::computeResourceLifetime(const std::vector<std::vector<TouchType>>& touches_list) const
        -> std::vector<ResourceLifetime> {
    std::vector<ResourceLifetime> resource_lifetimes(m_resources.size());
    for (std::uint32_t r{ 0 }; r < m_resources.size(); ++r) {
        const auto& touches = touches_list[r];
        if (touches.empty()) {
            continue;
        }
        resource_lifetimes[r] =
                ResourceLifetime{ .first = std::ranges::min(touches, {}, &TouchType::pass_index).pass_index,
                                  .last = std::ranges::max(touches, {}, &TouchType::pass_index).pass_index };
    }

    return resource_lifetimes;
}

/*auto th::RenderGraph::cullPasses(const std::vector<std::vector<TouchType>>& touches_list) const -> std::vector<bool> {
    std::vector needed(m_setup_passes.size(), false);
    std::vector<std::unordered_set<uint32_t>> dependencies(m_setup_passes.size());
    std::queue<uint32_t> q;

    for (auto touches : touches_list) {
        if (touches.size() < 2) {
            continue;
        }
        std::ranges::sort(touches, [](const TouchType& a, const TouchType& b) {
            return a.pass_index < b.pass_index;
        });
        auto last_writer{ -1 };
        for (const auto [pass_idx, access] : touches) {
            if (access == AccessType::Read && last_writer != -1 && last_writer != pass_idx) {
                dependencies[pass_idx].insert(last_writer);
            }
            if (access == AccessType::Write) {
                last_writer = pass_idx;
            }
        }
    }

    return needed;
}*/
