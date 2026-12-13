set(MODULE_FILES
        render_graph.cppm
        render_graph_resource.cppm
        render_graph_rendering_attachment.cppm
)

set(SRC_FILES
        render_graph.cpp
)

target_sources(${PROJECT_NAME}
        PUBLIC FILE_SET thyme_rg TYPE CXX_MODULES FILES ${MODULE_FILES}
        PRIVATE ${SRC_FILES}
)