SET(MODULE_FILES
        render_graph.cppm
        renderer.cppm
        texture_manager.cppm
)

set(SRC_FILES
        render_graph.cpp
        renderer.cpp
        texture_manager.cpp
)

target_sources(${PROJECT_NAME}
        PUBLIC FILE_SET thyme_render_system TYPE CXX_MODULES FILES ${MODULE_FILES}
        PRIVATE ${SRC_FILES}
)

add_subdirectory(vulkan)
add_subdirectory(passes)