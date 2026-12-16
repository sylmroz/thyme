SET(MODULE_FILES
        driver.cppm
        renderer.cppm
        texture_manager.cppm
        viewport.cppm
)

set(SRC_FILES
        renderer.cpp
        texture_manager.cpp
)

target_sources(${PROJECT_NAME}
        PUBLIC FILE_SET thyme_render_system TYPE CXX_MODULES FILES ${MODULE_FILES}
        PRIVATE ${SRC_FILES}
)

add_subdirectory(vulkan)
add_subdirectory(passes)
add_subdirectory(rg)